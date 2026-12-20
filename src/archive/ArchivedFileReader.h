#ifndef ARCHIVEDFILEREADER_H
#define ARCHIVEDFILEREADER_H
#include "Reader.h"
#include <memory>

class ArchivedFileReader : public Reader
{
protected:
	ArchivedFileReader(std::shared_ptr<Reader> reader, uint64_t size)
		: m_reader(reader), m_uncompressedLength(size) {}
public:
	uint64_t length() override { return m_uncompressedLength; }
protected:
	std::shared_ptr<Reader> m_reader;
	uint64_t m_uncompressedLength;
	int64_t m_lastReadEnd = 0, m_compressedOffset = 0;
	char m_buffer[4096];
};

#endif
