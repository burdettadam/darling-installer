project(darling-installer)

cmake_minimum_required(VERSION 3.13)

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH}
	"${CMAKE_CURRENT_SOURCE_DIR}/cmake_modules/")

add_definitions(-D_FILE_OFFSET_BITS=64)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC -nostdinc -nostdinc++ -std=c++11")

add_definitions(-DRECEIPTS_DIR="/private/var/db/receipts")

include_directories(
	${CMAKE_SOURCE_DIR}/src/external/icu/icuSources/common
	${CMAKE_CURRENT_SOURCE_DIR}/src
)

include(darling_exe)
include(InstallSymlink)

option(DARLING_INSTALLER_INFRA_TESTS "Build guest journal qualification executables" OFF)
set(INSTALLER_INFRA_DIR "${CMAKE_SOURCE_DIR}/src/installer-infrastructure")

# What both the command line tools and the Installer application are built from
set(INSTALLER_ENGINE_SOURCES
	src/archive/FileReader.cpp
	src/archive/XARArchive.cpp
	src/archive/SubReader.cpp
	src/archive/GzipReader.cpp
	src/archive/CPIOArchive.cpp
	src/archive/PbzxReader.cpp
	${CMAKE_SOURCE_DIR}/src/external/bomutils/src/BomReader.cpp
	${INSTALLER_INFRA_DIR}/InstallerBomAdapter.cpp
	${INSTALLER_INFRA_DIR}/InstallJournal.cpp
	${INSTALLER_INFRA_DIR}/ReceiptTransaction.cpp
	src/pkg/DistributionXml.mm
	src/pkg/ChoicesXml.mm
	src/pkg/ChoiceScript.mm
	src/pkg/PackageInfoXml.cpp
	src/pkg/ReceiptsDb.cpp
	src/pkg/Installer.cpp
	src/pkg/BundlePackage.cpp
	src/pkg/InstallerDelegate.cpp
	src/pkg/Volumes.cpp
	src/pkg/Uninstaller.cpp
)

include_directories(${INSTALLER_INFRA_DIR} ${CMAKE_SOURCE_DIR}/src/external/bomutils/src ${CMAKE_SOURCE_DIR}/src/external/sqlite)

add_darling_executable(installer
	${INSTALLER_ENGINE_SOURCES}
	src/main.cpp
	src/main-lsbom.cpp
	src/main-installer.cpp
	src/main-uninstaller.cpp
	src/main-pkgutil.cpp
)

target_link_libraries(installer z lzma darling_xar_archive xml2 cxx CoreFoundation Foundation sqlite3)
add_darling_executable(installer-journal
	${INSTALLER_INFRA_DIR}/journal-recovery.cpp
	${INSTALLER_INFRA_DIR}/ReceiptTransaction.cpp
	${INSTALLER_INFRA_DIR}/InstallJournal.cpp)
target_link_libraries(installer-journal sqlite3 cxx)
install(TARGETS installer-journal RUNTIME DESTINATION libexec/darling/usr/sbin)
if(DARLING_INSTALLER_INFRA_TESTS)
	add_darling_executable(installer-receipt-pair-test
		${INSTALLER_INFRA_DIR}/receipt-pair-test.cpp
		${INSTALLER_INFRA_DIR}/ReceiptTransaction.cpp
		${INSTALLER_INFRA_DIR}/InstallJournal.cpp)
	target_compile_options(installer-receipt-pair-test PRIVATE -UNDEBUG)
	target_link_libraries(installer-receipt-pair-test sqlite3 cxx)
endif()
install(TARGETS installer RUNTIME DESTINATION libexec/darling/usr/bin)

set(BINARY_PACKAGING_MODE ON)
InstallSymlink(installer libexec/darling/usr/bin/uninstaller)
InstallSymlink(installer libexec/darling/usr/bin/pkgutil)
# installer(8) lives in /usr/sbin on macOS
InstallSymlink(../bin/installer libexec/darling/usr/sbin/installer)

install(FILES installer.8 DESTINATION libexec/darling/usr/share/man/man8)

# Installer.app: a window for the same engine. It registers itself for .pkg and .mpkg files
# (CFBundleDocumentTypes in its Info.plist), so LaunchServices opens packages with it.
# Unlike on macOS it is built from the installer's own sources, not from PackageKit.
if (COMPONENT_gui)
	add_darling_executable(InstallerApp
		${INSTALLER_ENGINE_SOURCES}
		src/app/main.m
		src/app/InstallerAppDelegate.m
		src/app/InstallerWindowController.mm
		src/app/HTMLText.m
	)
	set_target_properties(InstallerApp PROPERTIES OUTPUT_NAME Installer)
	set_source_files_properties(
		src/app/main.m
		src/app/InstallerAppDelegate.m
		src/app/InstallerWindowController.mm
		src/app/HTMLText.m
		PROPERTIES COMPILE_FLAGS -fobjc-arc)
	target_link_libraries(InstallerApp z lzma darling_xar_archive xml2 cxx AppKit CoreFoundation Foundation objc)

	target_link_libraries(InstallerApp sqlite3)

	set(Installer_contents "libexec/darling/System/Library/CoreServices/Installer.app/Contents")
	file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/PkgInfo "APPLinst")
	install(TARGETS InstallerApp RUNTIME DESTINATION ${Installer_contents}/MacOS)
	install(FILES
			${CMAKE_CURRENT_SOURCE_DIR}/src/app/Info-Installer.plist
		DESTINATION ${Installer_contents}
		RENAME Info.plist)
	install(FILES ${CMAKE_CURRENT_BINARY_DIR}/PkgInfo DESTINATION ${Installer_contents})
endif()
