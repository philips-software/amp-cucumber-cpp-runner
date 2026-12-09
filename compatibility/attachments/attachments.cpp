#include "cucumber_cpp/Steps.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
    const std::filesystem::path compatibilityPath = std::filesystem::path{ __FILE__ }.parent_path();
}

WHEN(R"(the string {string} is attached as {string})", (const std::string& text, const std::string& mediaType))
{
    Attach(text, mediaType);
}

WHEN(R"(the string {string} is logged)", (const std::string& text))
{
    Log(text);
}

WHEN(R"(text with ANSI escapes is logged)")
{
    Log("This displays a \x1b[31mr\x1b[0m\x1b[91ma\x1b[0m\x1b[33mi\x1b[0m\x1b[32mn\x1b[0m\x1b[34mb\x1b[0m\x1b[95mo\x1b[0m\x1b[35mw\x1b[0m");
}

WHEN(R"(the following string is attached as {string}:)", (const std::string& mediaType))
{
    Attach(docString->content, mediaType);
}

WHEN(R"(an array with {int} bytes is attached as {string})", (std::int32_t size, const std::string& mediaType))
{
    std::string data(size, '\0');
    std::iota(data.begin(), data.end(), 0);
    std::stringstream stream{ data };
    Attach(stream, mediaType);
}

WHEN(R"(a PDF document is attached and renamed)")
{
    std::ifstream pdfFile{ compatibilityPath / "document.pdf", std::ios::binary };
    Attach(pdfFile, cucumber_cpp::AttachOptions{ "application/pdf", "renamed.pdf" });
}

WHEN(R"(a link to {string} is attached)", (const std::string& url))
{
    Link(url);
}

WHEN(R"(the string {string} is attached as {string} before a failure)", (const std::string& text, const std::string& mediaType))
{
    Attach(text, mediaType);
    throw std::runtime_error{ "whoops" };
}
