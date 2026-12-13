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
