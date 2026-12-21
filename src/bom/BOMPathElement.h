#ifndef BOMPATHELEMENT_H
#define BOMPATHELEMENT_H
#include "bom.h"
#include "be.h"
#include "BOMStore.h"
#include <memory>
#include <string>
#include <ctime>
#include <stdexcept>
#include <stdint.h>

// Wrapper for BOMPathRecord
class BOMPathElement
{
public:
	BOMPathElement() {}
    explicit BOMPathElement(const installerinfra::BomEntry& e)
        : m_name(e.name), m_link(e.linkTarget), m_size64(0), m_record{}
    {
        m_record.fileType=static_cast<BOMFileType>(e.type);
        m_record.architecture=htobe16(e.architecture);
        m_record.fileMode=htobe16(e.mode);
        m_record.uid=htobe32(e.uid);
        m_record.gid=htobe32(e.gid);
        m_record.mtime=htobe32(e.mtime);
        m_record.size32=htobe32(e.size32);
        m_record.crc32=htobe32(e.checksumOrDevice);
    }
	
	const std::string& name() const { return m_name; }
	BOMFileType type() const { return m_record.fileType; }
	bool isDirectory() const { return type() == kBOMFileTypeDirectory; }
	
	/* cpu_type_t */
	uint16_t architecture() const { return be(m_record.architecture); }
	
	uint16_t mode() const { return be(m_record.fileMode); }
	uint32_t uid() const { return be(m_record.uid); }
	uint32_t gid() const { return be(m_record.gid); }
	time_t mtime() const { return be(m_record.mtime); }
	uint32_t size32() const { return be(m_record.size32); }
	
	uint64_t size64() const { return m_size64; }
	
	uint32_t crc32() const
	{
		if (type() != kBOMFileTypeFile)
			throw std::logic_error("Cannot call crc32() on a non-file");
		
		return be(m_record.crc32);
	}
	
	uint32_t deviceNode() const
	{
		if (type() != kBOMFileTypeDevice)
			throw std::logic_error("Cannot call deviceNode() on a non-device");
		
		return be(m_record.devNode);
	}
	
	const std::string& linkTarget() const
	{
		if (type() != kBOMFileTypeSymlink)
			throw std::logic_error("Cannot call linkTarget() on a non-symlink");
		return m_link;
	}
private:
	std::string m_name, m_link;
	uint64_t m_size64;
	BOMPathRecord m_record;
};

#endif /* BOMPATHELEMENT_H */

