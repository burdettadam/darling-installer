#ifndef BOMFILESBTREE_H
#define BOMFILESBTREE_H
#include "BOMStore.h"
#include "bom.h"
#include <map>
#include <string>
#include "BOMPathElement.h"

class BOMFilesBTree
{
public:
    explicit BOMFilesBTree(std::shared_ptr<BOMStore> store);
	enum
	{
		// Listing this directory will output a single directory named '.' (the root)
		kAbstractRootParent = 0,
		// Refers to the root ('.') directory
		kRootDirectory
	};
	
	void listDirectory(uint32_t parentID, std::map<uint32_t, BOMPathElement>& contents);
	
	bool lookupPath(const std::string& relative, BOMPathElement& entry);
private:
    std::shared_ptr<BOMStore> m_store;
    uint32_t m_root=1;
    std::map<uint32_t,std::map<uint32_t,BOMPathElement>> m_children;
    std::map<std::string,BOMPathElement> m_paths;
};

#endif /* BOMFILESBTREE_H */

