#include "BOMFilesBTree.h"
#include <algorithm>

void BOMFilesBTree::listDirectory(uint32_t parentID, std::map<uint32_t, BOMPathElement>& contents)
{
	std::vector<BOMBTreeNode> leaves;
	BOMPathKey key;
	
	contents.clear();
	
	key.parentItemID = htobe32(parentID);
	key.name[0] = 0;
	
	// The entire parent is the search range, including subsequent leaves
	// that start with another child of the same directory.
	leaves = findLeafNodes(&key, [](const void* left, const void* right) {
		auto a = be(static_cast<const BOMPathKey*>(left)->parentItemID);
		auto b = be(static_cast<const BOMPathKey*>(right)->parentItemID);
		return a < b ? Smaller : a > b ? Greater : Equal;
	});
	
	for (BOMBTreeNode& leaf : leaves)
	{
		BOMBTreeNode::RecordIterator<BOMPathKey> it;
		
		it = std::lower_bound(leaf.begin<BOMPathKey>(), leaf.end<BOMPathKey>(), key.parentItemID,
			[](const BOMPathKey* k, uint32_t v) {
				return be(k->parentItemID) < be(v);
		});
		
		while (it != leaf.end<BOMPathKey>())
		{
			BOMPathKey* lkey;
			BOMLeafDescriptor* ldesc;
			BOMPathRecord* ldata;
			
			lkey = *it;
			
			if (lkey->parentItemID != key.parentItemID)
				break;
			
			ldesc = leaf.getRecordData<BOMLeafDescriptor>(it.index());
			ldata = m_store->getBlockData<BOMPathRecord>(be(ldesc->recordID));
			
			// TODO: size64
			contents[be(ldesc->itemID)] = BOMPathElement(lkey->name, ldata, 0);
			++it;
		}
	}
}

bool BOMFilesBTree::lookupPath(const std::string& relative, BOMPathElement& entry)
{
	uint32_t parent = kRootDirectory;
	std::map<uint32_t, BOMPathElement> children;
	for (size_t start = 0; start < relative.size();)
	{
		const auto end = relative.find('/', start);
		const auto component = relative.substr(start, end - start);
		if (component.empty() || component == "." || component == "..")
			return false;
		listDirectory(parent, children);
		auto found = std::find_if(children.begin(), children.end(),
			[&](const std::pair<const uint32_t, BOMPathElement>& child) {
				return child.second.name() == component;
			});
		if (found == children.end())
			return false;
		if (end == std::string::npos)
		{
			entry = found->second;
			return true;
		}
		if (!found->second.isDirectory())
			return false;
		parent = found->first;
		start = end + 1;
	}
	return false;
}
