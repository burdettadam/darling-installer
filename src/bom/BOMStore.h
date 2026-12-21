#ifndef BOMSTORE_H
#define	BOMSTORE_H
#include "../archive/Reader.h"
#include <vector>
#include <string>
#include <memory>
#include <stdint.h>
#include "bom.h"
#include "be.h"
#include "BomReader.h"

class BOMFilesBTree;

class BOMStore : public std::enable_shared_from_this<BOMStore>
{
public:
	BOMStore(std::shared_ptr<Reader> input);
	~BOMStore();
	
	std::shared_ptr<BOMFilesBTree> getFilesTree();
	
private:
    std::vector<uint8_t> m_data;
    std::vector<installerinfra::BomEntry> m_entries;
    friend class BOMFilesBTree;
};

#endif	/* BOMSTORE_H */

