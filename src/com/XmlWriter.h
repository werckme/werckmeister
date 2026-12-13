#pragma once

#include <ostream>
#include <vector>
#include <string>
#include <map>
#include <memory>
#include <stdexcept>

namespace com
{
    class XmlWriterException : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    class XmlWriterNode
    {
    public:
        typedef std::unique_ptr<XmlWriterNode> NodePtr;
        typedef std::vector<NodePtr> Nodes;
        typedef std::string AttrKey;
        typedef std::string AttrValue;
        typedef std::map<AttrKey, AttrValue> Attributes;
        XmlWriterNode() {}
        explicit XmlWriterNode(const std::string &name);
        XmlWriterNode(XmlWriterNode *parent, const std::string &name);
        virtual ~XmlWriterNode() = default;
        XmlWriterNode(const XmlWriterNode&) = delete;
        XmlWriterNode& operator=(const XmlWriterNode&) = delete;
        XmlWriterNode(XmlWriterNode&&) = delete;
        XmlWriterNode& operator=(XmlWriterNode&&) = delete;
        XmlWriterNode& open(const std::string &name);
        XmlWriterNode& close();
        XmlWriterNode& attr(const std::string &name, const std::string &value);
        XmlWriterNode& text(const std::string &text);
        void write(std::ostream &os) const;
        static void validateName(const std::string &name);
        static std::string escapeText(const std::string &text);
        static std::string escapeAttributeValue(const std::string &value);
    private:
        XmlWriterNode *parent = nullptr;
        bool isRoot() const { return parent == nullptr; }
        int indent = 0;
        static const char indentChar = '\t';
        std::string name, textValue;
        Nodes children;
        Attributes attributes;
    };
}
