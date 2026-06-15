# Web Scraper

A simple and efficient C++ application that fetches HTML content from local files or URLs, parses HTML elements, and exports the results to CSV and JSON formats.

Video demo URL: https://youtu.be/XirY_mV1plU

## Features

- **Local File Support**: Read HTML files from disk
- **URL Fetching**: Download HTML from HTTP/HTTPS URLs (Windows via WinHTTP)
- **HTML Parsing**: Extract:
  - Page title (`<title>` tags)
  - All links with href and text (`<a>` tags)
  - Headings (`<h1>` and `<h2>` tags)
- **Dual Export Formats**: Save results as CSV and JSON
- **Cross-Platform**: Uses standard C++17 with Windows-specific URL support

## Requirements

- **C++17** or later
- **CMake 3.16+** (for building)
- **Windows** (with Visual C++ 2019 or later for URL support)
- **WinHTTP** (built into Windows)

## Building

### Using CMake (Recommended)

```bash
cd web_scraper
cmake --build build --config Debug
```

Or from the repository root:

```powershell
cmake --build build --config Debug
```

### Using Active File Build (cl.exe)

The VS Code `C/C++: cl.exe build active file` task is now configured to compile `main.cpp` with C++17 support. The task can be run from the Command Palette (`Ctrl+Shift+P`).

## Running the Application

### From Repository Root

```bash
cd C:\Users\User\OneDrive\Desktop\web_scraper
.\build\Debug\web_scraper.exe
```

Or if compiled from `src`:

```bash
.\src\main.exe
```

### Interactive Mode

The program prompts for input:

```
Simple HTML reader and exporter
Enter the path to an HTML file or URL (default: data/input.html): 
```

### Examples

#### Local File
```
.\build\Debug\web_scraper.exe
< data/input.html
```

#### Remote URL
```
.\build\Debug\web_scraper.exe
< https://arc.dev/talent-blog/web-developer-interview-questions
```

#### Default (data/input.html)
```
.\build\Debug\web_scraper.exe
< 
```

Just press Enter to use the default path.

## Output

Results are saved in the current working directory:

- `data/results.csv` — Comma-separated values with extracted elements
- `data/results.json` — JSON array with proper escaping

### CSV Format

```
Title: Page Title Here
Link: https://example.com (Text: Link Text)
Heading: Section Heading
```

### JSON Format

```json
[
  "Title: Page Title Here",
  "Link: https://example.com (Text: Link Text)",
  "Heading: Section Heading"
]
```

## Project Structure

```
web_scraper/
├── CMakeLists.txt          # CMake build configuration
├── README.md               # This file
├── src/
│   ├── main.cpp            # Main application source
│   └── main.exe            # Compiled executable (after build)
├── include/
│   └── utils.h             # Utility header (optional)
├── data/
│   ├── input.html          # Sample input file
│   ├── results.csv         # Generated output
│   └── results.json        # Generated output
├── build/                  # CMake build artifacts
│   └── Debug/
│       └── web_scraper.exe # Built executable
└── tests/                  # Test files (optional)
```

## Build Tasks (VS Code)

### CMake: build (Default)
Builds the entire project via CMake. Includes C++17 support and WinHTTP linking.

### C/C++: cl.exe build active file
Directly compiles `main.cpp` in the active editor. Now includes `/std:c++17` flag for C++17 support.

## Implementation Notes

- **URL Support**: Uses Windows WinHTTP API for HTTPS support with automatic redirect handling
- **HTML Parsing**: Regex-based extraction with support for multi-line HTML and case-insensitive tag matching
- **Directory Handling**: Automatically creates `data/` directory if missing when saving results
- **Output Path Resolution**: 
  - Local files: Results saved to the input file's parent directory
  - URLs: Results saved to `data/` in the current working directory

## Limitations

- Regex-based parsing; not suitable for complex nested HTML
- No external HTML parser library (by design)
- Windows-only URL support (local file mode works on all platforms)
- Limited to titles, links, and h1/h2 headings

## Future Enhancements

- Cross-platform URL fetching (libcurl integration)
- Additional HTML element extraction (tables, images, etc.)
- Command-line arguments for batch processing
- More robust HTML entity decoding
- Parallel URL fetching

## License

MIT License (or specify your license here)

## Author

Created with C++17 and CMake

---

**Last Updated**: 2026-06-15
