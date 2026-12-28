#ifndef XML_XML_ELEMENT_HPP
#define XML_XML_ELEMENT_HPP

#include <cstdint>
#include <list>
#include <ostream>
#include <string>
#include <string_view>

namespace cucumber_cpp::library::xml
{
    // An XML element, including its children, held in memory. Nothing is written until
    // `stream << element` writes it as a document, starting with an `<?xml version="1.0"?>`
    // declaration, so failures of that stream reach the caller instead of a destructor.
    // Output is tab-indented, an element without content is written as `<name />`.
    // An element is meant to hold either CDATA or child elements.
    // Characters that XML 1.0 forbids (control characters other than tab, line feed and
    // carriage return) are written as the visible text `&#N;`.
    struct XmlElement
    {
        explicit XmlElement(std::string_view name);

        XmlElement& Attribute(std::string_view name, std::string_view value);
        XmlElement& Attribute(std::string_view name, float value);
        XmlElement& Attribute(std::string_view name, std::uint64_t value);
        XmlElement& CData(std::string_view text);

        // The returned reference stays valid when more children are added
        XmlElement& Child(std::string_view name);

        friend std::ostream& operator<<(std::ostream& stream, const XmlElement& element);

    private:
        void Write(std::ostream& stream, const std::string& indent) const;

        std::string name;
        std::string attributes;
        std::string text;
        std::list<XmlElement> children;
    };
}

#endif
