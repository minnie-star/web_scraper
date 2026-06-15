#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <regex>
#include <string>
#include <vector>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#pragma comment(lib, "winhttp.lib")
#endif

// Trims leading and trailing whitespace from a string.
// Parameters: input - the string to trim
// Returns: trimmed string with whitespace removed from both ends
static std::string trim(const std::string& input) {
    auto begin = input.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    auto end = input.find_last_not_of(" \t\r\n");
    return input.substr(begin, end - begin + 1);
}

// Checks if a given path is a URL (http:// or https://).
// Parameters: path - the input path to check
// Returns: true if path starts with http:// or https://, false otherwise
static bool isURL(const std::string& path) {
    std::string lower = path;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return lower.rfind("http://", 0) == 0 || lower.rfind("https://", 0) == 0;
}

#ifdef _WIN32
// Converts a UTF-8 narrow string to a wide string (UTF-16) for Windows APIs.
// Parameters: narrow - the UTF-8 encoded string to convert
// Returns: wide string (UTF-16) or empty string on conversion failure
static std::wstring widen(const std::string& narrow) {
    if (narrow.empty()) {
        return {};
    }

    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, narrow.c_str(), -1, nullptr, 0);
    if (sizeNeeded <= 0) {
        return {};
    }

    std::vector<wchar_t> wideBuffer(sizeNeeded);
    if (MultiByteToWideChar(CP_UTF8, 0, narrow.c_str(), -1, wideBuffer.data(), sizeNeeded) == 0) {
        return {};
    }

    if (!wideBuffer.empty() && wideBuffer.back() == L'\0') {
        wideBuffer.pop_back();
    }
    return std::wstring(wideBuffer.begin(), wideBuffer.end());
}

// Fetches HTML content from a URL using Windows WinHTTP API.
// Supports HTTP and HTTPS with automatic redirect handling.
// Parameters: url - the URL to fetch
// Returns: HTML content as string or empty string on failure
static std::string fetchURL(const std::string& url) {
    std::wstring wideUrl = widen(url);
    URL_COMPONENTS components{};
    components.dwStructSize = sizeof(components);
    components.dwSchemeLength = (DWORD)-1;
    components.dwHostNameLength = (DWORD)-1;
    components.dwUrlPathLength = (DWORD)-1;
    components.dwExtraInfoLength = (DWORD)-1;

    if (!WinHttpCrackUrl(wideUrl.c_str(), static_cast<DWORD>(wideUrl.size()), 0, &components)) {
        return {};
    }

    std::wstring host(components.lpszHostName, components.dwHostNameLength);
    std::wstring path(components.lpszUrlPath, components.dwUrlPathLength);
    if (components.dwExtraInfoLength > 0 && components.lpszExtraInfo) {
        path.append(components.lpszExtraInfo, components.dwExtraInfoLength);
    }

    INTERNET_PORT port = components.nPort;
    DWORD secure = (components.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;

    HINTERNET session = WinHttpOpen(L"Web Scraper/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        return {};
    }

    HINTERNET connect = WinHttpConnect(session, host.c_str(), port, 0);
    if (!connect) {
        WinHttpCloseHandle(session);
        return {};
    }

    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, secure);
    if (!request) {
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return {};
    }

    DWORD redirectPolicy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirectPolicy, sizeof(redirectPolicy));

    bool success = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                   WinHttpReceiveResponse(request, nullptr);
    if (!success) {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return {};
    }

    std::string content;
    DWORD bytesAvailable = 0;
    while (WinHttpQueryDataAvailable(request, &bytesAvailable) && bytesAvailable > 0) {
        std::vector<char> buffer(bytesAvailable);
        DWORD bytesRead = 0;
        if (!WinHttpReadData(request, buffer.data(), bytesAvailable, &bytesRead) || bytesRead == 0) {
            break;
        }
        content.append(buffer.data(), bytesRead);
    }

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return content;
}
#endif

// Reads HTML content from either a local file or a URL.
// Automatically detects if the path is a URL (http/https) or a local file path.
// Parameters: path - the file path or URL to read from
// Returns: HTML content as string or empty string on failure
static std::string readFile(const std::string& path) {
    if (isURL(path)) {
#ifdef _WIN32
        return fetchURL(path);
#else
        return {};
#endif
    }

    std::ifstream input(path);
    if (!input) {
        return {};
    }

    return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

// Parses HTML content to extract titles, links, and headings.
// Uses regex-based extraction for <title>, <a href>, <h1>, and <h2> tags.
// Parameters: html - the HTML content to parse
// Returns: vector of strings with extracted elements (title, links, headings)
std::vector<std::string> parseHTML(const std::string& html) {
    std::vector<std::string> results;

    std::regex titleRe("<title>([\\s\\S]*?)</title>", std::regex::icase);
    std::smatch match;
    if (std::regex_search(html, match, titleRe)) {
        results.push_back("Title: " + match[1].str());
    }

    std::regex linkRe("<a[^>]*href=[\\\"']([^\\\"']+)[\\\"'][^>]*>([\\s\\S]*?)</a>", std::regex::icase);
    auto linksBegin = std::sregex_iterator(html.begin(), html.end(), linkRe);
    auto linksEnd = std::sregex_iterator();
    for (auto i = linksBegin; i != linksEnd; ++i) {
        results.push_back("Link: " + (*i)[1].str() + " (Text: " + (*i)[2].str() + ")");
    }

    std::regex headingRe("<h[1-2][^>]*>([\\s\\S]*?)</h[1-2]>", std::regex::icase);
    auto headingsBegin = std::sregex_iterator(html.begin(), html.end(), headingRe);
    auto headingsEnd = std::sregex_iterator();
    for (auto i = headingsBegin; i != headingsEnd; ++i) {
        results.push_back("Heading: " + (*i)[1].str());
    }

    return results;
}

// Saves parsed HTML data to a CSV file.
// Each item in the data vector is written as a single line.
// Parameters: filename - the output CSV file path, data - vector of strings to save
// Returns: true on success, false if file could not be opened
static bool saveToCSV(const std::filesystem::path& filename, const std::vector<std::string>& data) {
    std::ofstream output(filename);
    if (!output.is_open()) {
        return false;
    }

    for (const auto& item : data) {
        output << item << "\n";
    }
    return true;
}

// Saves parsed HTML data to a JSON file in array format.
// Properly escapes backslashes and quotes in the JSON strings.
// Parameters: filename - the output JSON file path, data - vector of strings to save
// Returns: true on success, false if file could not be opened
static bool saveToJSON(const std::filesystem::path& filename, const std::vector<std::string>& data) {
    std::ofstream output(filename);
    if (!output.is_open()) {
        return false;
    }

    output << "[\n";
    for (size_t i = 0; i < data.size(); ++i) {
        const std::string& item = data[i];
        output << "  \"";
        for (char c : item) {
            if (c == '\\') {
                output << "\\\\";
            } else if (c == '"') {
                output << "\\\"";
            } else {
                output << c;
            }
        }
        output << "\"";
        if (i + 1 < data.size()) {
            output << ",";
        }
        output << "\n";
    }
    output << "]\n";
    return true;
}

// Determines the output directory for saving results.
// For URLs, saves to the "data" directory relative to the current working directory.
// For local files, saves to the same directory as the input file.
// Parameters: inputPath - the input file path or URL
// Returns: filesystem path representing the output directory
static std::filesystem::path resolveOutputDirectory(const std::string& inputPath) {
    if (isURL(inputPath)) {
        return std::filesystem::current_path() / "data";
    }

    std::filesystem::path path(inputPath);
    if (path.has_parent_path()) {
        return path.parent_path();
    }
    return std::filesystem::current_path();
}

int main() {
    std::cout << "Simple HTML reader and exporter\n";
    std::cout << "Enter the path to an HTML file or URL (default: data/input.html): ";

    std::string inputPath;
    std::getline(std::cin, inputPath);
    inputPath = trim(inputPath);
    if (inputPath.empty()) {
        inputPath = "data/input.html";
    }

    std::string html = readFile(inputPath);
    if (html.empty()) {
        std::cerr << "Failed to read HTML from '" << inputPath << "'." << std::endl;
        return 1;
    }

    std::vector<std::string> data = parseHTML(html);
    if (data.empty()) {
        std::cerr << "No title, links, or headings found in the HTML content." << std::endl;
        return 1;
    }

    std::filesystem::path outputDirectory = resolveOutputDirectory(inputPath);
    std::error_code ec;
    if (!std::filesystem::create_directories(outputDirectory, ec) && ec) {
        std::cerr << "Failed to create output directory '" << outputDirectory.string() << "': " << ec.message() << std::endl;
        return 1;
    }

    std::filesystem::path csvPath = outputDirectory / "results.csv";
    std::filesystem::path jsonPath = outputDirectory / "results.json";

    if (!saveToCSV(csvPath, data)) {
        std::cerr << "Failed to save '" << csvPath.string() << "'." << std::endl;
        return 1;
    }

    if (!saveToJSON(jsonPath, data)) {
        std::cerr << "Failed to save '" << jsonPath.string() << "'." << std::endl;
        return 1;
    }

    std::cout << "Done. Results saved to '" << csvPath.string() << "' and '" << jsonPath.string() << "'." << std::endl;
    return 0;
}

