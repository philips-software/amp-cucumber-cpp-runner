#include "cucumber_cpp/library/xml/XmlElement.hpp"
#include "fmt/format.h"
#include <cstdint>
#include <ostream>
#include <string>
#include <string_view>

namespace cucumber_cpp::library::xml
{
    namespace
    {
        constexpr std::string_view cdataStart{ "<![CDATA[" };
        constexpr std::string_view cdataEnd{ "]]>" };
        constexpr unsigned char firstPrintableCharacter{ 32 };

        // see https://www.w3.org/TR/xml/#charsets
        bool IsForbidden(unsigned char byte)
        {
            return byte < firstPrintableCharacter && byte != '\t' && byte != '\n' && byte != '\r';
        }

        void AppendEscapedAttributeValue(std::string& destination, std::string_view value)
        {
            for (const char c : value)
            {
                const auto byte = static_cast<unsigned char>(c);

                if (c == '&')
                {
                    destination += "&amp;";
                }
                else if (c == '<')
                {
                    destination += "&lt;";
                }
                else if (c == '"')
                {
                    destination += "&quot;";
                }
                else if (IsForbidden(byte))
                {
                    destination += fmt::format("&amp;#{};", byte);
                }
                else if (byte < firstPrintableCharacter)
                {
                    destination += fmt::format("&#{:02};", byte);
                }
                else
                {
                    destination += c;
                }
            }
        }

        void AppendCDataContent(std::string& destination, std::string_view content)
        {
            for (const char c : content)
            {
                const auto byte = static_cast<unsigned char>(c);

                if (IsForbidden(byte))
                {
                    destination += fmt::format("&#{};", byte);
                }
                else
                {
                    destination += c;
                }
            }
        }
    }

    XmlElement::XmlElement(std::ostream& stream, std::string_view name)
        : output{ stream }
        , name{ name }
        , depth{ 0 }
    {
        output << "<?xml version=\"1.0\"?>\n";
    }

    XmlElement::XmlElement(XmlElement& parent, std::string_view name)
        : output{ parent.children }
        , name{ name }
        , depth{ parent.depth + 1 }
    {
    }

    XmlElement::~XmlElement()
    {
        const std::string indent(depth, '\t');
        const auto childLines = children.str();

        output << indent << '<' << name << attributes;

        if (text.empty() && childLines.empty())
        {
            output << " />\n";
        }
        else
        {
            output << '>' << text;

            if (!childLines.empty())
            {
                output << '\n'
                       << childLines << indent;
            }

            output << "</" << name << ">\n";
        }
    }

    XmlElement& XmlElement::Attribute(std::string_view name, std::string_view value)
    {
        attributes += ' ';
        attributes += name;
        attributes += "=\"";
        AppendEscapedAttributeValue(attributes, value);
        attributes += '"';
        return *this;
    }

    XmlElement& XmlElement::Attribute(std::string_view name, float value)
    {
        return Attribute(name, fmt::format("{:.9g}", static_cast<double>(value)));
    }

    XmlElement& XmlElement::Attribute(std::string_view name, std::uint64_t value)
    {
        return Attribute(name, std::to_string(value));
    }

    XmlElement& XmlElement::CData(std::string_view text)
    {
        // "]]>" terminates a CDATA section, so it is split over two sections
        for (auto pos = text.find(cdataEnd); pos != std::string_view::npos; pos = text.find(cdataEnd))
        {
            this->text += cdataStart;
            AppendCDataContent(this->text, text.substr(0, pos + 2));
            this->text += cdataEnd;
            text.remove_prefix(pos + 2);
        }

        this->text += cdataStart;
        AppendCDataContent(this->text, text);
        this->text += cdataEnd;
        return *this;
    }
}
