#include "ReceiptsDb.h"
#include "Uninstaller.h"
#include "JournalAttempt.h"
#include <unistd.h>
#include <memory>
#include <CoreFoundation/CFPropertyList.h>
#include <CoreFoundation/CFData.h>
#include <fcntl.h>
#include <cstdlib>
#include <cstdio>
#include <stdexcept>
#include <ctime>
#include <sstream>
#include <cstring>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include "archive/FileReader.h"
#include "CFStringUtil.h"

static std::string cfstring2stdstring(CFStringRef str);
static CFStringRef string2cfstring(const char* str);
static void mkdirs(const char* dir);
static std::string getReceiptsPath(const char* identifier, const char* ext);

bool ReceiptsDb::getInstalledPackageInfo(const char* identifier, ReceiptsDb::InstalledPackageInfo& info)
{
	std::string path;
	CFDataRef data;
	CFDateRef date;
	CFDictionaryRef plist;
	std::unique_ptr<Reader> fileReader;
	std::unique_ptr<UInt8[]> fileData;
	
	path = getReceiptsPath(identifier, ".plist");
	
	if (::access(path.c_str(), F_OK) != 0)
		return false;
	
	fileReader.reset(new FileReader(path));
	fileData.reset(new UInt8[fileReader->length()]);
	
	if (fileReader->read(fileData.get(), fileReader->length(), 0) != fileReader->length())
		throw std::runtime_error("Short read in getInstalledPackageInfo()");
	
	data = CFDataCreate(nullptr, fileData.get(), fileReader->length());
	fileData.reset(nullptr);
	
	plist = (CFDictionaryRef) CFPropertyListCreateWithData(nullptr, data,
			kCFPropertyListImmutable, nullptr, nullptr);
	CFRelease(data);
	
	if (plist == nullptr || CFGetTypeID(plist) != CFDictionaryGetTypeID())
	{
		if (plist) CFRelease(plist);
		throw std::runtime_error("Failed to parse receipt dictionary");
	}
	
	std::unique_ptr<const void, decltype(&CFRelease)> plistOwner(plist, CFRelease);
	info.identifier = cfstring2stdstring((CFStringRef) CFDictionaryGetValue(plist, CFSTR("PackageIdentifier")));
	info.version = cfstring2stdstring((CFStringRef) CFDictionaryGetValue(plist, CFSTR("PackageVersion")));
	info.prefixPath = cfstring2stdstring((CFStringRef) CFDictionaryGetValue(plist, CFSTR("InstallPrefixPath")));
	info.installProcessName = cfstring2stdstring((CFStringRef) CFDictionaryGetValue(plist, CFSTR("InstallProcessName")));
	info.packageFileName = cfstring2stdstring((CFStringRef) CFDictionaryGetValue(plist, CFSTR("PackageFileName")));
	
	date = (CFDateRef) CFDictionaryGetValue(plist, CFSTR("InstallDate"));
	info.installDate = date && CFGetTypeID(date) == CFDateGetTypeID() ? CFDateGetAbsoluteTime(date) : 0;
	
	return true;
}

bool ReceiptsDb::getInstalledPackageInfo(const char* identifier, std::string& plistXml)
{
	std::string path;
	std::unique_ptr<Reader> fileReader;
	std::unique_ptr<UInt8[]> fileData;
	CFDataRef data;
	CFDictionaryRef plist;
	
	path = getReceiptsPath(identifier, ".plist");
	
	if (::access(path.c_str(), F_OK) != 0)
		return false;
	
	fileReader.reset(new FileReader(path));
	fileData.reset(new UInt8[fileReader->length()]);
	
	if (fileReader->read(fileData.get(), fileReader->length(), 0) != fileReader->length())
		throw std::runtime_error("Short read in getInstalledPackageInfo()");
	
	data = CFDataCreate(nullptr, fileData.get(), fileReader->length());
	fileData.reset(nullptr);
	
	plist = (CFDictionaryRef) CFPropertyListCreateWithData(nullptr, data,
			kCFPropertyListImmutable, nullptr, nullptr);
	CFRelease(data);
	
	if (plist == nullptr || CFGetTypeID(plist) != CFDictionaryGetTypeID())
	{
		if (plist) CFRelease(plist);
		throw std::runtime_error("Failed to parse receipt dictionary");
	}
	data = CFPropertyListCreateData(nullptr, plist,
			kCFPropertyListXMLFormat_v1_0, 0, nullptr);
	CFRelease(plist);
	
	if (data == nullptr)
		throw std::runtime_error("Cannot serialize receipt dictionary");
	plistXml.assign((const char*) CFDataGetBytePtr(data), CFDataGetLength(data));
	CFRelease(data);
	
	return true;
}

std::shared_ptr<BOMStore> ReceiptsDb::getInstalledPackageBOM(const char* identifier)
{
	std::shared_ptr<BOMStore> store;
	std::string path;
	
	path = getReceiptsPath(identifier, ".bom");
	
	if (::access(path.c_str(), F_OK) != 0)
		return store;
	
	store.reset(new BOMStore(std::make_shared<FileReader>(path)));
	
	return store;
}

// A missing value reads as empty. One that cannot be converted must not: an empty
// prefix would make uninstall remove the BOM names from the root.
static std::string cfstring2stdstring(CFStringRef str)
{
	std::string result;
	
	if (str != nullptr && (CFGetTypeID(str) != CFStringGetTypeID() ||
			!cfStringToUtf8(str, result) || result.find('\0') != std::string::npos))
		throw std::runtime_error("Receipt holds a string that is not valid Unicode");
	
	return result;
}

static void mkdirs(const char* dir)
{
	std::string path(dir);
	for (size_t pos = 1; pos <= path.size(); ++pos)
	{
		if (pos < path.size() && path[pos] != '/')
			continue;
		std::string part = path.substr(0, pos);
		if (::mkdir(part.c_str(), 0755) == 0)
			continue;
		struct stat st;
		if (errno != EEXIST || ::stat(part.c_str(), &st) != 0 || !S_ISDIR(st.st_mode))
			throw std::runtime_error("Cannot create receipt directory: " + part);
	}
}

std::vector<uint8_t> ReceiptsDb::serializeInstalledPackageInfo(const ReceiptsDb::InstalledPackageInfo& info)
{
	CFDictionaryRef plist;
	CFTypeRef keys[6], values[6];
	CFDataRef plistData;
	keys[0] = CFSTR("PackageIdentifier");
	keys[1] = CFSTR("PackageVersion");
	keys[2] = CFSTR("InstallPrefixPath");
	keys[3] = CFSTR("InstallProcessName");
	keys[4] = CFSTR("PackageFileName");
	keys[5] = CFSTR("InstallDate");
	
	values[0] = string2cfstring(info.identifier.c_str());
	values[1] = string2cfstring(info.version.c_str());
	values[2] = string2cfstring(info.prefixPath.c_str());
	values[3] = string2cfstring(info.installProcessName.c_str());
	values[4] = string2cfstring(info.packageFileName.c_str());
	values[5] = CFDateCreate(nullptr, info.installDate);
	
	plist = CFDictionaryCreate(nullptr, keys, values, 6,
			&kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	
	for (CFTypeRef v : values)
		CFRelease(v);
	
	plistData = CFPropertyListCreateData(nullptr, plist,
			kCFPropertyListBinaryFormat_v1_0, 0, nullptr);
	CFRelease(plist);
	
	if (plistData == nullptr)
		throw std::runtime_error("Cannot generate .plist");
	
	std::vector<uint8_t> bytes;
	try
	{
		const UInt8* data = CFDataGetBytePtr(plistData);
		bytes.assign(data, data + CFDataGetLength(plistData));
	}
	catch (...)
	{
		CFRelease(plistData);
		throw;
	}
	CFRelease(plistData);
	return bytes;
}

static CFStringRef string2cfstring(const char* str)
{
	return CFStringCreateWithCString(nullptr, str, kCFStringEncodingUTF8);
}

static std::string getReceiptsPath(const char* identifier, const char* ext)
{
	if (!identifier || !ReceiptsDb::isValidIdentifier(identifier))
		throw std::runtime_error("Invalid package identifier");
	std::string path;
	path = RECEIPTS_DIR;
	path += '/';
	path += identifier;
	path += ext;
	
	return path;
}

bool ReceiptsDb::isValidIdentifier(const std::string& identifier)
{
	return !identifier.empty() && identifier != "." && identifier != ".." &&
			identifier.find('/') == std::string::npos && identifier.find('\0') == std::string::npos;
}

std::set<std::string> ReceiptsDb::getInstalledPackages()
{
	std::set<std::string> rv;
	DIR* d;
	struct dirent* ent;
	
	d = opendir(RECEIPTS_DIR);
	if (!d)
		return rv;
	
	while ((ent = readdir(d)) != nullptr)
	{
		size_t len = strlen(ent->d_name);
		
		if (len > 6 && strcmp(ent->d_name + len - 6, ".plist") == 0)
		{
			ent->d_name[len - 6] = '\0';
			rv.insert(ent->d_name);
		}
	}
	
	closedir(d);
	return rv;
}

void ReceiptsDb::removePackage(const char* identifier, bool removePayload)
{
	// Validate the identifier before opening the database; all mutators share
	// one lease and preserve the original native receipts until publication.
	getReceiptsPath(identifier, ".plist");
	using namespace installerinfra;
	JournalAttempt attempt(prepareJournalPath(), identifier, "/", "",
		removePayload ? Operation::Uninstall : Operation::Forget);
	std::unique_ptr<Uninstaller> uninstaller;
	if (removePayload)
	{
		InstalledPackageInfo info;
		if (!getInstalledPackageInfo(identifier, info))
			throw std::runtime_error("No such package is installed");
		if (info.prefixPath.empty() || info.prefixPath.front() != '/')
			throw std::runtime_error("Invalid install prefix");
		auto bom = getInstalledPackageBOM(identifier);
		if (!bom)
			throw std::runtime_error("No BOM available for uninstall; use pkgutil --forget to remove receipts only");
		uninstaller.reset(new Uninstaller(bom, info.prefixPath.c_str()));
	}
	attempt.stage(RECEIPTS_DIR, identifier, ReceiptPair{}, true);
	attempt.applying();
	if (uninstaller)
		uninstaller->uninstall();
	attempt.publishing();
	attempt.publish(RECEIPTS_DIR, identifier);
	attempt.committed();
}

std::string ReceiptsDb::prepareJournalPath()
{
	mkdirs(RECEIPTS_DIR);
	return std::string(RECEIPTS_DIR) + "/.darling-install-journal.sqlite3";
}
