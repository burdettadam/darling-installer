#ifndef RECEIPTSDB_H
#define RECEIPTSDB_H
#include <string>
#include <vector>
#include <stdint.h>
#include <memory>
#include <set>
#include "bom/BOMStore.h"

namespace ReceiptsDb
{
	// Corresponds to a plist in RECEIPTS_DIR
	struct InstalledPackageInfo
	{
		std::string identifier, version, prefixPath;
		double installDate; // AbsoluteTime
		std::string packageFileName, installProcessName;
	};
	
	// An identifier names files in the receipts directory. pkgbuild(1) documents no
	// character set, so only what would make it a path is refused.
	bool isValidIdentifier(const std::string& identifier);

	bool getInstalledPackageInfo(const char* identifier, InstalledPackageInfo& info);
	bool getInstalledPackageInfo(const char* identifier, std::string& plist);
	std::shared_ptr<BOMStore> getInstalledPackageBOM(const char* identifier);
	
	std::vector<uint8_t> serializeInstalledPackageInfo(const InstalledPackageInfo& info);

	
	std::set<std::string> getInstalledPackages();
	std::string prepareJournalPath();
	void removePackage(const char* identifier, bool removePayload);
}

#endif /* RECEIPTSDB_H */

