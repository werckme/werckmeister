#include <ostream>
#include <vector>
#include <string>
#include <map>
namespace com
{
    class XmlWriterNode
    {
    public:
        typedef std::vector<XmlWriterNode> NodePool;
        typedef std::vector<const XmlWriterNode*> CNodes;
        typedef std::string AttrKey;
        typedef std::string AttrValue;
        typedef std::map<AttrKey, AttrValue> Attributes;
        XmlWriterNode() {}
        XmlWriterNode(const std::string name);
        virtual ~XmlWriterNode();
        XmlWriterNode(XmlWriterNode *parent, NodePool *nodePool);
        XmlWriterNode& open(const std::string &name);
        XmlWriterNode& close();
        XmlWriterNode& attr(const std::string &name, const std::string &value);
        XmlWriterNode& text(const std::string &text);
        void write(std::ostream &os) const;
    private:
        XmlWriterNode *parent = nullptr;
        bool isRoot() const { return parent == nullptr; }
        int indent = 0;
        static const char indentChar = '\t';
        std::string name, textValue;
        NodePool* nodePool = nullptr;
        CNodes children;
        Attributes attributes;
    };
}
