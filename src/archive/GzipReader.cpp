#include "GzipReader.h"
#include "gzip.h"
#include "be.h"
#include <algorithm>
#include <stdexcept>

GzipReader::GzipReader(std::shared_ptr<Reader> reader)
	: ArchivedFileReader(reader, 0)
{
	if (!isGzip(reader))
		throw std::runtime_error("Invalid gzip header");

	uint32_t size;
	if (reader->read(&size, sizeof(size), reader->length() - sizeof(size)) != sizeof(size))
		throw std::runtime_error("Cannot read gzip footer");
	m_uncompressedLength = le32toh(size);
	if (inflateInit2(&m_strm, 16 + MAX_WBITS) != Z_OK)
		throw std::runtime_error("Cannot initialize gzip decoder");
}

GzipReader::~GzipReader()
{
	inflateEnd(&m_strm);
}

bool GzipReader::isGzip(std::shared_ptr<Reader> reader)
{
	gzip_header hdr;
	return reader->read(&hdr, sizeof(hdr), 0) == sizeof(hdr) &&
		   hdr.id1 == 0x1f && hdr.id2 == 0x8b;
}

int32_t GzipReader::read(void* buf, int32_t count, uint64_t offset)
{
	if (count < 0)
		return -1;
	if (count == 0 || offset >= length())
		return 0;

	// Replay gzip on backward seeks and discard bounded chunks on forward seeks.
	if (offset < static_cast<uint64_t>(m_lastReadEnd))
	{
		restartDecoder();
		m_lastReadEnd = 0;
		m_compressedOffset = 0;
		m_finished = false;
	}
	char discarded[4096];
	while (static_cast<uint64_t>(m_lastReadEnd) < offset)
	{
		const int32_t skip = std::min<uint64_t>(offset - m_lastReadEnd, sizeof(discarded));
		const int32_t skipped = readNext(discarded, skip);
		if (skipped <= 0)
			return skipped;
		m_lastReadEnd += skipped;
	}
	count = std::min<uint64_t>(count, length() - offset);
	const int32_t read = readNext(buf, count);
	if (read > 0)
		m_lastReadEnd += read;
	return read;
}

void GzipReader::restartDecoder()
{
	if (inflateReset(&m_strm) != Z_OK)
		throw std::runtime_error("Cannot reset gzip decoder");
	m_strm.next_in = nullptr;
	m_strm.avail_in = 0;
}

int32_t GzipReader::readNext(void* buf, int32_t count)
{
	if (m_finished)
		return 0;

	m_strm.next_out = (Bytef*) buf;
	m_strm.avail_out = count;

	while (m_strm.avail_out > 0)
	{
		int status;

		if (!m_strm.avail_in)
		{
			int32_t rd = m_reader->read(m_buffer, sizeof(m_buffer), m_compressedOffset);
			if (rd <= 0)
				throw std::runtime_error("Truncated compressed archive entry");
			m_compressedOffset += rd;
			m_strm.next_in = (Bytef*) m_buffer;
			m_strm.avail_in = rd;
		}

		status = inflate(&m_strm, Z_NO_FLUSH);
		if (status < 0)
			throw std::runtime_error("inflate error");
		else if (status == Z_STREAM_END)
		{
			m_finished = true;
			break;
		}
	}

	return count - m_strm.avail_out;
}
