#include "XmlWriter.h"
#include <cassert>
#include <algorithm>
#include <cctype>

namespace
{
    const size_t NodePoolReserve = 100;
}

namespace com
{

    XmlWriterNode::XmlWriterNode(const std::string name)
        : name(name)
    {
    }

    XmlWriterNode::~XmlWriterNode()
    {
        if (nodePool != nullptr && isRoot())
        {
            delete nodePool;
        }
    }

    XmlWriterNode::XmlWriterNode(XmlWriterNode *parent, NodePool *nodePool) :
          parent(parent)
        , nodePool(nodePool)
    {
        assert(nodePool != nullptr && parent != nullptr);
    }

    XmlWriterNode& XmlWriterNode::open(const std::string &name)
    {
        if (nodePool == nullptr && isRoot())
        {
            nodePool = new NodePool;
            nodePool->reserve(NodePoolReserve);
        }
        XmlWriterNode newNode(this, nodePool);
        newNode.name = name;
        newNode.indent = indent + 1;
        nodePool->emplace_back(newNode);
        XmlWriterNode& ref = nodePool->back();
        children.push_back(&ref);
        return ref;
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
        bool isWhitespace = name.empty() || std::any_of(name.begin(), name.end(), [](unsigned char c)
        {
            return std::isspace(c);
        });
        if (isWhitespace)
        {
            throw std::runtime_error("attribute name contains whitespaces");
        }
        attributes[name] = value;
        return *this;
    }

    XmlWriterNode& XmlWriterNode::text(const std::string &text)
    {
        textValue = text;
        return *this;
    }

    void XmlWriterNode::write(std::ostream &os) const
    {
        os << "<" << name;
        for (const auto& keyValue : attributes)
        {
            auto [key, value] = keyValue;
            os << " " << key << "=" << "\"" << value << "\"";
        }
        os << ">";
        for(auto child : children)
        {
            os << std::endl;
            os << std::string(child->indent, indentChar);
            child->write(os); 
        }
        if (children.empty())
        {
            if (!textValue.empty())
            {
                os << textValue;
            }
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
