#include "Uninstaller.h"
#include "ReceiptsDb.h"
#include <stdexcept>
#include <iostream>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#include <sys/stat.h>
#include "bom/BOMFilesBTree.h"

Uninstaller::Uninstaller(std::shared_ptr<BOMStore> bom, const char* prefix)
: m_tree(bom->getFilesTree()), m_prefix(prefix)
{
}

void Uninstaller::uninstall()
{
	// The BOM names are relative to the prefix; without one they would be taken from the root
	if (m_prefix.empty())
		throw std::runtime_error("The receipt has no InstallPrefixPath; refusing to remove files (pkgutil --forget discards it)");

	uninstall(BOMFilesBTree::kRootDirectory, m_prefix);
}

void Uninstaller::uninstall(uint32_t parentID, std::string path)
{
	if (!m_tree)
		return;
		
	// Walk the BOM tree and remove files
	std::map<uint32_t, BOMPathElement> files;
	const size_t pathLen = path.length();
	
	m_tree->listDirectory(parentID, files);
	
	for (const std::pair<uint32_t, BOMPathElement>& file : files)
	{
		const std::string& name = file.second.name();

		// A name that is not one path component would leave the install prefix
		if (name == ".." || name.find('/') != std::string::npos)
		{
			std::cerr << "Warning: skipping invalid name in BOM: " << name << std::endl;
			continue;
		}

		path.resize(pathLen);
		path += '/';
		path += name;
		
		if (file.second.type() == kBOMFileTypeDirectory)
		{
			struct stat st;
			if (::lstat(path.c_str(), &st) != 0) {
				if (errno == ENOENT) continue;
				throw std::runtime_error("Cannot inspect directory " + path + ": " + strerror(errno));
			}
			if (!S_ISDIR(st.st_mode))
				throw std::runtime_error("Installed directory changed type: " + path);
			uninstall(file.first, path);
			
			// Shared directories may remain nonempty; other failures require review.
			if (::rmdir(path.c_str()) != 0 && errno != ENOENT && errno != ENOTEMPTY && errno != EEXIST)
				throw std::runtime_error("Cannot remove directory " + path + ": " + strerror(errno));
		}
		else
		{
			// std::cout << "Unlink: " << path << std::endl;
			if (::unlink(path.c_str()) != 0 && errno != ENOENT)
				throw std::runtime_error("Cannot remove file " + path + ": " + strerror(errno));
		}
	}
}

