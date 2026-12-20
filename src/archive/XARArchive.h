#ifndef XARARCHIVE_H
#define XARARCHIVE_H
#include "RandomAccessDirectory.h"
#include <memory>
#include <stdint.h>

class XARArchive : public RandomAccessDirectory
{
public:
	XARArchive(std::shared_ptr<Reader> reader);
	virtual ~XARArchive();
	virtual Reader* openFile(const std::string& path) override;
	virtual std::vector<std::string> listFiles() override;
	bool containsFile(const std::string& path) override;
	bool fileMode(const std::string& path, unsigned& mode) override;
private:
	std::shared_ptr<Reader> m_reader;
};

#endif
