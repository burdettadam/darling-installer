#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "XARArchive.h"
#include "GzipReader.h"
#include "FileReader.h"

class ShortReader : public FileReader
{
public:
	using FileReader::FileReader;
	int32_t read(void* buf, int32_t count, uint64_t offset) override
	{
		return FileReader::read(buf, count > 31 ? 31 : count, offset);
	}
};

static void require(bool ok, const char* message)
{
	if (!ok)
		throw std::runtime_error(message);
}

// fixtures.py wraps the same gzip stream in deflate and bzip2 XAR members.
static void checkNested(XARArchive& archive, const char* path, const std::string& expected)
{
	std::shared_ptr<Reader> entry(archive.openFile(path));
	require(entry && GzipReader::isGzip(entry), "read gzip magic in compressed entry");
	GzipReader payload(entry);
	require(payload.length() == expected.size(), "read nested gzip footer");
	std::string suffix(73, '\0');
	const auto offset = expected.size() - suffix.size();
	require(payload.read(&suffix[0], suffix.size(), offset) == static_cast<int>(suffix.size()) &&
			suffix == expected.substr(offset), "seek ahead in nested payload");
	std::string actual(expected.size(), '\0');
	require(payload.read(&actual[0], actual.size(), 0) == static_cast<int>(actual.size()) &&
			actual == expected, "rewind and read nested payload");
}

int main(int argc, char** argv)
try
{
	require(argc == 2, "Expected nested.xar");
	XARArchive archive(std::make_shared<ShortReader>(argv[1]));
	std::string payload;
	for (unsigned i = 0; i < 512 * 256; ++i)
		payload += static_cast<char>(i & 255);
	checkNested(archive, "Contents/Payload", payload);
	checkNested(archive, "Contents/Scripts", payload);
	std::cout << "Compressed XAR entry offset reads and nested gzip passed\n";
}
catch (const std::exception& error)
{
	std::cerr << error.what() << '\n';
	return EXIT_FAILURE;
}
