#include "cucumber_cpp/library/xml/XmlElement.hpp"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstdint>
#include <sstream>
#include <string>

namespace cucumber_cpp::library::xml
{
    namespace
    {
        struct TestXmlElement : testing::Test
        {
            std::ostringstream stream;
        };
    }

    TEST_F(TestXmlElement, RootWritesDeclarationOnConstructionAndElementOnDestruction)
    {
        {
            const XmlElement root{ stream, "root" };

            EXPECT_THAT(stream.str(), testing::StrEq("<?xml version=\"1.0\"?>\n"));
        }

        EXPECT_THAT(stream.str(), testing::StrEq("<?xml version=\"1.0\"?>\n<root />\n"));
    }

    TEST_F(TestXmlElement, WritesAttributesInOrderEvenWhenAddedAfterChildren)
    {
        {
            XmlElement root{ stream, "root" };
            root.Attribute("b", "2");
            const XmlElement child{ root, "child" };
            root.Attribute("a", std::string{ "1" });
        }

        EXPECT_THAT(stream.str(), testing::StrEq("<?xml version=\"1.0\"?>\n<root b=\"2\" a=\"1\">\n\t<child />\n</root>\n"));
    }

    TEST_F(TestXmlElement, EscapesAttributeValues)
    {
        {
            XmlElement root{ stream, "root" };
            root.Attribute("value", std::string{ "&<>\"'\t\n\r\0\x01\x1b\x1f\xc3\xa9", 14 });
        }

        EXPECT_THAT(stream.str(), testing::HasSubstr(R"(value="&amp;&lt;>&quot;'&#09;&#10;&#13;&amp;#0;&amp;#1;&amp;#27;&amp;#31;)"
                                                     "\xc3\xa9\""));
    }

    TEST_F(TestXmlElement, FormatsFloatAttributesWithNineSignificantDigits)
    {
        {
            XmlElement root{ stream, "root" };
            root.Attribute("zero", 0.0F).Attribute("whole", 2.0F).Attribute("fraction", 0.001F).Attribute("small", 0.00001F).Attribute("large", 1234567890.0F);
        }

        EXPECT_THAT(stream.str(), testing::HasSubstr(R"(zero="0" whole="2" fraction="0.00100000005" small="9.99999975e-06" large="1.23456794e+09")"));
    }

    TEST_F(TestXmlElement, FormatsIntegerAttributes)
    {
        {
            XmlElement root{ stream, "root" };
            root.Attribute("zero", std::uint64_t{ 0 }).Attribute("max", std::uint64_t{ 18446744073709551615U });
        }

        EXPECT_THAT(stream.str(), testing::HasSubstr(R"(zero="0" max="18446744073709551615")"));
    }

    TEST_F(TestXmlElement, IndentsNestedElementsWithTabs)
    {
        {
            XmlElement root{ stream, "root" };
            {
                XmlElement child{ root, "child" };
                const XmlElement grandChild{ child, "grandchild" };
            }
            const XmlElement sibling{ root, "sibling" };
        }

        EXPECT_THAT(stream.str(), testing::StrEq("<?xml version=\"1.0\"?>\n"
                                                 "<root>\n"
                                                 "\t<child>\n"
                                                 "\t\t<grandchild />\n"
                                                 "\t</child>\n"
                                                 "\t<sibling />\n"
                                                 "</root>\n"));
    }

    TEST_F(TestXmlElement, WritesCDataInline)
    {
        {
            XmlElement root{ stream, "root" };
            XmlElement{ root, "child" }.Attribute("a", "1").CData("\n<text> & more\n");
            XmlElement{ root, "empty" }.CData("");
        }

        EXPECT_THAT(stream.str(), testing::StrEq("<?xml version=\"1.0\"?>\n"
                                                 "<root>\n"
                                                 "\t<child a=\"1\"><![CDATA[\n<text> & more\n]]></child>\n"
                                                 "\t<empty><![CDATA[]]></empty>\n"
                                                 "</root>\n"));
    }

    TEST_F(TestXmlElement, SplitsCDataTerminatorOverSections)
    {
        {
            XmlElement root{ stream, "root" };
            root.CData("a]]>b]]>");
        }

        EXPECT_THAT(stream.str(), testing::HasSubstr("<root><![CDATA[a]]]]><![CDATA[>b]]]]><![CDATA[>]]></root>"));
    }

    TEST_F(TestXmlElement, WritesForbiddenCharactersInCDataAsVisibleText)
    {
        {
            XmlElement root{ stream, "root" };
            root.CData(std::string{ "\t\n\r\0\x1b[31m]]>\x01", 13 });
        }

        EXPECT_THAT(stream.str(), testing::HasSubstr("<root><![CDATA[\t\n\r&#0;&#27;[31m]]]]><![CDATA[>&#1;]]></root>"));
    }
}
