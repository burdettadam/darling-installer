// Run against a mkbom tree with bin/tool, bin/alias -> tool and d1..d360/record.
#include "archive/FileReader.h"
#include "bom/BOMFilesBTree.h"
#include <unistd.h>

int main(int argc, char** argv)
{
	if (argc != 2)
		return 2;
	auto store = std::make_shared<BOMStore>(std::make_shared<FileReader>(argv[1]));
	auto tree = store->getFilesTree();
	BOMPathElement entry;
	if (!tree->lookupPath("bin/tool", entry) || entry.uid() != getuid() ||
		entry.gid() != getgid() || (entry.mode() & 07777) != 0755 ||
		!tree->lookupPath("bin/alias", entry) || entry.type() != kBOMFileTypeSymlink ||
		tree->lookupPath("bin/alias/record", entry) || tree->lookupPath("bin/../tool", entry))
		return 1;
	for (int n = 1; n <= 360; ++n)
		if (!tree->lookupPath("d" + std::to_string(n) + "/record", entry) ||
			entry.type() != kBOMFileTypeFile)
			return 1;
	return 0;
}
