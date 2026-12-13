#include <boost/test/unit_test.hpp>
#include <com/XmlWriter.h>
#include <sstream>

BOOST_AUTO_TEST_CASE(test_empty_xml_file)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode xmlWriter;
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_1)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html></html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_2)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html
        .open("header")
        .close();
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>\n\t<header></header>\n</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_3)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html
        .open("header")
            .open("title")
            .close()
        .close();
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>\n\t<header>\n\t\t<title></title>\n\t</header>\n</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_emptyAttr)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    BOOST_CHECK_THROW(html.attr("", ""), std::exception);
    BOOST_CHECK_THROW(html.attr(" ", ""), std::exception);
    BOOST_CHECK_THROW(html.attr(" html", ""), std::exception);
    BOOST_CHECK_THROW(html.attr("html ", ""), std::exception);
    BOOST_CHECK_THROW(html.attr("ht ml", ""), std::exception);
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_1_attr)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.attr("lang", "de");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html lang=\"de\"></html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_1_attributes)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.attr("lang", "de");
    html.attr("xlang", "xde");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html lang=\"de\" xlang=\"xde\"></html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_2_attr)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html
        .attr("lang", "de")
        .open("header")
        .attr("id", "mainEl")
        .close();
    html.write(ss);
    BOOST_CHECK_EQUAL("<html lang=\"de\">\n\t<header id=\"mainEl\"></header>\n</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_3_attr)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.attr("lang", "de")
        .open("header").attr("id", "mainEl")
            .open("title").attr("class", "xy")
            .close()
        .close();
    html.write(ss);
    BOOST_CHECK_EQUAL("<html lang=\"de\">\n\t<header id=\"mainEl\">\n\t\t<title class=\"xy\"></title>\n\t</header>\n</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_1_text)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.text("Hallo Welt!");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>Hallo Welt!</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_2_text)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html
        .open("header")
        .text("Hallo Welt!")
        .close()
        .text("bye");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>\n\t<header>Hallo Welt!</header>\n\tbye\n</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_file_depth_3_text)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html
        .open("header")
            .text("Hallo Welt!")
            .open("title")
            .text("How are we?")
            .close()
        .close();
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>\n\t<header>\n\t\t<title>How are we?</title>\n\t\tHallo Welt!\n\t</header>\n</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_invalid_element_names)
{
    using namespace com;
    BOOST_CHECK_THROW(XmlWriterNode(""), XmlWriterException);
    BOOST_CHECK_THROW(XmlWriterNode("ht ml"), XmlWriterException);
    BOOST_CHECK_THROW(XmlWriterNode("html><script>alert(1)</script"), XmlWriterException);
    XmlWriterNode html("html");
    BOOST_CHECK_THROW(html.open(""), XmlWriterException);
    BOOST_CHECK_THROW(html.open("1abc"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("-abc"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("a/b"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("a>"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("a\"b"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("a\nb"), XmlWriterException);
    BOOST_CHECK_THROW(html.open(std::string("a\0b", 3)), XmlWriterException);
    BOOST_CHECK_THROW(html.open(":a"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("a:"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("a:b:c"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("!--"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("?xml"), XmlWriterException);
    BOOST_CHECK_THROW(html.open("\xC3\xA4"), XmlWriterException);
    std::stringstream ss;
    html.write(ss);
    BOOST_CHECK_EQUAL("<html></html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_valid_names)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode root("score-partwise");
    root.attr("xml:lang", "de")
        .attr("xmlns:xlink", "http://www.w3.org/1999/xlink")
        .open("part_1.x")
            .attr("xlink:href", "a")
        .close();
    root.write(ss);
    BOOST_CHECK_EQUAL("<score-partwise xml:lang=\"de\" xmlns:xlink=\"http://www.w3.org/1999/xlink\">\n\t<part_1.x xlink:href=\"a\"></part_1.x>\n</score-partwise>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_invalid_attribute_names)
{
    using namespace com;
    XmlWriterNode html("html");
    BOOST_CHECK_THROW(html.attr("a=\"x\" onload", "alert(1)"), XmlWriterException);
    BOOST_CHECK_THROW(html.attr("a>", ""), XmlWriterException);
    BOOST_CHECK_THROW(html.attr("a/", ""), XmlWriterException);
    BOOST_CHECK_THROW(html.attr("a'", ""), XmlWriterException);
    BOOST_CHECK_THROW(html.attr("a\tb", ""), XmlWriterException);
    BOOST_CHECK_THROW(html.attr("1a", ""), XmlWriterException);
    std::stringstream ss;
    html.write(ss);
    BOOST_CHECK_EQUAL("<html></html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_attribute_value_escaping)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.attr("a", "\"><script>alert('x')</script>&amp;");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html a=\"&quot;&gt;&lt;script&gt;alert(&apos;x&apos;)&lt;/script&gt;&amp;amp;\"></html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_attribute_value_whitespace)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.attr("a", "x\ty\nz\r");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html a=\"x&#9;y&#10;z&#13;\"></html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_text_escaping)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.text("</html><script>alert(\"x\")</script> & ]]> <![CDATA[ <!-- <?xml");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>&lt;/html&gt;&lt;script&gt;alert(\"x\")&lt;/script&gt; &amp; ]]&gt; &lt;![CDATA[ &lt;!-- &lt;?xml</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_text_entities_are_not_passed_through)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.text("&lt; &#60; &xxe;");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>&amp;lt; &amp;#60; &amp;xxe;</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_text_utf8)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    // ä, €, 𝄞 (U+1D11E, G clef)
    html.text("\xC3\xA4 \xE2\x82\xAC \xF0\x9D\x84\x9E");
    html.attr("a", "\xF0\x9D\x84\x9E");
    html.write(ss);
    BOOST_CHECK_EQUAL("<html a=\"\xF0\x9D\x84\x9E\">\xC3\xA4 \xE2\x82\xAC \xF0\x9D\x84\x9E</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_invalid_characters)
{
    using namespace com;
    XmlWriterNode html("html");
    const std::vector<std::string> invalid = {
        std::string("a\0b", 3),
        "a\x01",
        "a\x08",
        "a\x0B",
        "a\x0C",
        "a\x1B",
        "a\x1F",
        "\xEF\xBF\xBE", // U+FFFE
        "\xEF\xBF\xBF", // U+FFFF
    };
    for (const auto &str : invalid)
    {
        BOOST_CHECK_THROW(html.text(str), XmlWriterException);
        BOOST_CHECK_THROW(html.attr("a", str), XmlWriterException);
    }
}

BOOST_AUTO_TEST_CASE(test_xml_invalid_utf8)
{
    using namespace com;
    XmlWriterNode html("html");
    const std::vector<std::string> invalid = {
        "\x80",             // lone continuation byte
        "\xBF",
        "\xC3",             // truncated
        "\xE2\x82",         // truncated
        "\xF0\x9D\x84",     // truncated
        "\xC3\x28",         // bad continuation byte
        "\xC0\xBC",         // overlong '<'
        "\xC1\xBF",         // overlong
        "\xE0\x80\xBC",     // overlong '<'
        "\xF0\x80\x80\xBC", // overlong '<'
        "\xED\xA0\x80",     // surrogate U+D800
        "\xED\xBF\xBF",     // surrogate U+DFFF
        "\xF4\x90\x80\x80", // > U+10FFFF
        "\xF8\x88\x80\x80\x80",
        "\xFE",
        "\xFF",
    };
    for (const auto &str : invalid)
    {
        BOOST_CHECK_THROW(html.text(str), XmlWriterException);
        BOOST_CHECK_THROW(html.attr("a", str), XmlWriterException);
    }
}

BOOST_AUTO_TEST_CASE(test_xml_failed_call_keeps_previous_value)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html.attr("a", "1").text("ok");
    BOOST_CHECK_THROW(html.attr("a", "\x01"), XmlWriterException);
    BOOST_CHECK_THROW(html.text("\x01"), XmlWriterException);
    html.write(ss);
    BOOST_CHECK_EQUAL("<html a=\"1\">ok</html>", ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_write_without_name)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode xmlWriter;
    BOOST_CHECK_THROW(xmlWriter.write(ss), XmlWriterException);
}

BOOST_AUTO_TEST_CASE(test_xml_many_nodes)
{
    using namespace com;
    const int numChildren = 1000;
    std::stringstream ss;
    std::string expected = "<root>";
    XmlWriterNode root("root");
    std::vector<XmlWriterNode*> children;
    for (int i = 0; i < numChildren; ++i)
    {
        children.push_back(&root.open("c"));
    }
    for (int i = 0; i < numChildren; ++i)
    {
        children[i]->attr("n", std::to_string(i)).open("d").text(std::to_string(i));
        expected += "\n\t<c n=\"" + std::to_string(i) + "\">\n\t\t<d>" + std::to_string(i) + "</d>\n\t</c>";
    }
    expected += "\n</root>";
    BOOST_CHECK(&children.front()->close() == &root);
    root.write(ss);
    BOOST_CHECK_EQUAL(expected, ss.str());
}

BOOST_AUTO_TEST_CASE(test_xml_parent_constructor_validates_name)
{
    using namespace com;
    XmlWriterNode html("html");
    BOOST_CHECK_THROW(XmlWriterNode(&html, "a><script"), XmlWriterException);
    BOOST_CHECK_THROW(XmlWriterNode(nullptr, ""), XmlWriterException);
}

BOOST_AUTO_TEST_CASE(test_xml_siblings_without_blank_lines)
{
    using namespace com;
    std::stringstream ss;
    XmlWriterNode html("html");
    html
        .open("head")
            .open("title").text("a").close()
            .open("meta").close()
        .close()
        .open("body").close();
    html.write(ss);
    BOOST_CHECK_EQUAL("<html>\n\t<head>\n\t\t<title>a</title>\n\t\t<meta></meta>\n\t</head>\n\t<body></body>\n</html>", ss.str());
}
