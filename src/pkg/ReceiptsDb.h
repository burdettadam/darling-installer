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
	
	bool getInstalledPackageInfo(const char* identifier, InstalledPackageInfo& info);
	bool getInstalledPackageInfo(const char* identifier, std::string& plist);
	std::shared_ptr<BOMStore> getInstalledPackageBOM(const char* identifier);
	
	std::vector<uint8_t> serializeInstalledPackageInfo(const InstalledPackageInfo& info);

	
	std::set<std::string> getInstalledPackages();
	std::string prepareJournalPath();
	enum class Removal { ReceiptOnly, PayloadAndReceipt };
	void removePackage(const char* identifier, Removal mode);
}

#endif /* RECEIPTSDB_H */

