#ifndef XML_XML_ELEMENT_HPP
#define XML_XML_ELEMENT_HPP

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

namespace cucumber_cpp::library::xml
{
    // An XML element that writes itself, including its children, to its output
    // when it is destroyed. A root element writes to a stream and starts it with an
    // `<?xml version="1.0"?>` declaration; a child element writes into its parent.
    // Output is tab-indented, an element without content is written as `<name />`.
    // An element is meant to hold either CDATA or child elements.
    // Characters that XML 1.0 forbids (control characters other than tab, line feed and
    // carriage return) are written as the visible text `&#N;`.
    struct XmlElement
    {
        XmlElement(std::ostream& stream, std::string_view name);
        XmlElement(XmlElement& parent, std::string_view name);

        XmlElement(const XmlElement&) = delete;
        XmlElement& operator=(const XmlElement&) = delete;
        XmlElement(XmlElement&&) = delete;
        XmlElement& operator=(XmlElement&&) = delete;
        ~XmlElement();

        XmlElement& Attribute(std::string_view name, std::string_view value);
        XmlElement& Attribute(std::string_view name, float value);
        XmlElement& Attribute(std::string_view name, std::uint64_t value);
        XmlElement& CData(std::string_view text);

    private:
        std::ostream& output;
        std::string name;
        std::size_t depth;
        std::string attributes;
        std::string text;
        std::ostringstream children;
    };
}

#endif
