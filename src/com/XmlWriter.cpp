#include "XmlWriter.h"

namespace
{
    enum class EscapeMode { Text, Attribute };

    bool isAsciiLetter(char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    bool isAsciiDigit(char c)
    {
        return c >= '0' && c <= '9';
    }

    bool isNameStartChar(char c)
    {
        return isAsciiLetter(c) || c == '_';
    }

    bool isNameChar(char c)
    {
        return isNameStartChar(c) || isAsciiDigit(c) || c == '-' || c == '.';
    }

    // XML 1.0 "Char" production
    bool isXmlChar(char32_t cp)
    {
        return cp == 0x9 || cp == 0xA || cp == 0xD
            || (cp >= 0x20 && cp <= 0xD7FF)
            || (cp >= 0xE000 && cp <= 0xFFFD)
            || (cp >= 0x10000 && cp <= 0x10FFFF);
    }

    char32_t decodeUtf8(const std::string &str, size_t &pos)
    {
        const auto lead = static_cast<unsigned char>(str[pos]);
        size_t length = 0;
        char32_t cp = 0;
        char32_t min = 0;
        if (lead < 0x80)
        {
            ++pos;
            return lead;
        }
        else if ((lead & 0xE0) == 0xC0)
        {
            length = 2; cp = lead & 0x1F; min = 0x80;
        }
        else if ((lead & 0xF0) == 0xE0)
        {
            length = 3; cp = lead & 0x0F; min = 0x800;
        }
        else if ((lead & 0xF8) == 0xF0)
        {
            length = 4; cp = lead & 0x07; min = 0x10000;
        }
        else
        {
            throw com::XmlWriterException("invalid UTF-8 sequence");
        }
        if (pos + length > str.size())
        {
            throw com::XmlWriterException("truncated UTF-8 sequence");
        }
        for (size_t i = 1; i < length; ++i)
        {
            const auto cont = static_cast<unsigned char>(str[pos + i]);
            if ((cont & 0xC0) != 0x80)
            {
                throw com::XmlWriterException("invalid UTF-8 sequence");
            }
            cp = (cp << 6) | (cont & 0x3F);
        }
        if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
        {
            throw com::XmlWriterException("invalid UTF-8 sequence");
        }
        pos += length;
        return cp;
    }

    std::string escape(const std::string &input, EscapeMode mode)
    {
        std::string result;
        result.reserve(input.size());
        size_t pos = 0;
        while (pos < input.size())
        {
            const size_t start = pos;
            const char32_t cp = decodeUtf8(input, pos);
            if (!isXmlChar(cp))
            {
                throw com::XmlWriterException("character not allowed in XML: U+" + std::to_string(static_cast<unsigned long>(cp)));
            }
            switch (cp)
            {
            case '&': result += "&amp;"; continue;
            case '<': result += "&lt;"; continue;
            case '>': result += "&gt;"; continue;
            // a raw CR would be normalized away by any XML parser
            case '\r': result += "&#13;"; continue;
            }
            if (mode == EscapeMode::Attribute)
            {
                switch (cp)
                {
                case '"': result += "&quot;"; continue;
                case '\'': result += "&apos;"; continue;
                case '\t': result += "&#9;"; continue;
                case '\n': result += "&#10;"; continue;
                }
            }
            result.append(input, start, pos - start);
        }
        return result;
    }
}

namespace com
{

    XmlWriterNode::XmlWriterNode(const std::string &name)
        : name(name)
    {
        validateName(name);
    }

    XmlWriterNode::XmlWriterNode(XmlWriterNode *parent, const std::string &name) :
          parent(parent)
        , indent(parent != nullptr ? parent->indent + 1 : 0)
        , name(name)
    {
        validateName(name);
    }

    void XmlWriterNode::validateName(const std::string &name)
    {
        bool expectStart = true;
        bool hadColon = false;
        for (char c : name)
        {
            if (expectStart)
            {
                if (!isNameStartChar(c))
                {
                    throw XmlWriterException("invalid XML name: '" + name + "'");
                }
                expectStart = false;
                continue;
            }
            if (c == ':' && !hadColon)
            {
                hadColon = true;
                expectStart = true;
                continue;
            }
            if (!isNameChar(c))
            {
                throw XmlWriterException("invalid XML name: '" + name + "'");
            }
        }
        if (expectStart)
        {
            throw XmlWriterException("invalid XML name: '" + name + "'");
        }
    }

    std::string XmlWriterNode::escapeText(const std::string &text)
    {
        return escape(text, EscapeMode::Text);
    }

    std::string XmlWriterNode::escapeAttributeValue(const std::string &value)
    {
        return escape(value, EscapeMode::Attribute);
    }

    XmlWriterNode& XmlWriterNode::open(const std::string &name)
    {
        children.push_back(std::make_unique<XmlWriterNode>(this, name));
        return *children.back();
    }

    XmlWriterNode& XmlWriterNode::close()
    {
        if (isRoot())
        {
            return *this;
        }
        return *parent;
    }

    XmlWriterNode& XmlWriterNode::attr(const std::string &name, const std::string &value)
    {
        validateName(name);
        attributes[name] = escapeAttributeValue(value);
        return *this;
    }

    XmlWriterNode& XmlWriterNode::text(const std::string &text)
    {
        textValue = escapeText(text);
        return *this;
    }

    void XmlWriterNode::write(std::ostream &os) const
    {
        if (name.empty())
        {
            throw XmlWriterException("can not write a node without name");
        }
        os << "<" << name;
        for (const auto& [key, value] : attributes)
        {
            os << " " << key << "=\"" << value << "\"";
        }
        os << ">";
        for(const auto &child : children)
        {
            os << std::endl;
            os << std::string(child->indent, indentChar);
            child->write(os);
        }
        if (children.empty())
        {
            os << textValue;
            os << "</" << name << ">";
        }
        else
        {
            if (!textValue.empty())
            {
                os << std::string(indent+1, indentChar) << textValue << std::endl;
            }
            os << std::string(indent, indentChar) << "</" << name << ">";
        }
        if (!isRoot())
        {
            os << std::endl;
        }
    }
}
