#ifndef GZIPREADER_H
#define GZIPREADER_H
#include "ArchivedFileReader.h"
#include <zlib.h>
#include <memory>

class GzipReader : public ArchivedFileReader
{
public:
	GzipReader(std::shared_ptr<Reader> reader);
	~GzipReader() override;
	int32_t read(void* buf, int32_t count, uint64_t offset) override;
	static bool isGzip(std::shared_ptr<Reader> reader);
private:
	void restartDecoder();
	int32_t readNext(void* buf, int32_t count);
	bool m_finished = false;
	z_stream m_strm{};
};

#endif
