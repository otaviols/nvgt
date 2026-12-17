/* filesystem.cpp - filesystem functions code
 * Originally these consisted of Angelscript's filesystem addon but with the class removed, however are in the process of being replaced with Poco::File.
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2025 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
*/

#include <array>
#include <string>
#include <angelscript.h> // the actual Angelscript header
#include <scriptarray.h>
#include <Poco/DirectoryIterator.h>
#include <Poco/Exception.h>
#include <Poco/File.h>
#include <Poco/Glob.h>
#include <Poco/Path.h>
#include <Poco/Timestamp.h>
#include <Poco/UnicodeConverter.h>
#include <SDL3/SDL.h>
#include "nvgt_angelscript.h" // nvgt's Angelscript implementation needed for get_array_type

using namespace std;
using namespace Poco;

#include <string.h>

bool FileHardLink(const std::string& source, const std::string& target) {
	try {
		Poco::File(source).linkTo(target, Poco::File::LINK_HARD);
	} catch (Poco::Exception) {
		return false;
	}
	return true;
}

bool FNMatch(const std::string& file, const std::string& pattern) {
	try {
		return Glob(pattern).match(file);
	} catch(Exception& e) { return false; }
}

// Includes below only used for this function, the Angelscript filesystem functions are faster than Poco's directory iterators where we have to repeatedly call GetFileAttributes to determine whether each item is a file or directory.
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <dirent.h>
#endif

CScriptArray* FindFiles(const string& path) {
	// Obtain a pointer to the engine
	asIScriptContext* ctx = asGetActiveContext();
	asIScriptEngine* engine = ctx->GetEngine();

	// TODO: This should only be done once
	// TODO: This assumes that CScriptArray was already registered
	asITypeInfo* arrayType = get_array_type("array<string>");

	// Create the array object
	CScriptArray* array = CScriptArray::Create(arrayType);

	#if defined(_WIN32)
	// Windows uses UTF16 so it is necessary to convert the string
	std::wstring bufUTF16;
	UnicodeConverter::toUTF16(path, bufUTF16);

	WIN32_FIND_DATAW ffd;
	HANDLE hFind = FindFirstFileExW(bufUTF16.c_str(), FindExInfoStandard, &ffd, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
	if (INVALID_HANDLE_VALUE == hFind)
		return array;

	do {
		// Skip directories
		if ((ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
			continue;

		// Convert the file name back to UTF8
		char bufUTF8[1024];
		WideCharToMultiByte(CP_UTF8, 0, ffd.cFileName, -1, bufUTF8, 1024, 0, 0);

		// Add the file to the array
		array->Resize(array->GetSize() + 1);
		((string*)(array->At(array->GetSize() - 1)))->assign(bufUTF8);
	} while (FindNextFileW(hFind, &ffd) != 0);

	FindClose(hFind);
	#else
	int wildcard = path.rfind('/');
	if (wildcard == std::string::npos) wildcard = path.rfind('\\');
	string currentPath = path;
	string Wildcard = "*";
	if (wildcard != std::string::npos) {
		currentPath = path.substr(0, wildcard + 1);
		Wildcard = path.substr(wildcard + 1);
	} else {
		currentPath = "./";
		Wildcard = path;
	}
	dirent* ent = 0;
	DIR* dir = opendir(currentPath.c_str());
	if (!dir) return array;
	while ((ent = readdir(dir)) != NULL) {
		const string filename = ent->d_name;

		// Skip . and ..
		if (filename[0] == '.')
			continue;

		// Skip sub directories
		string fullname = currentPath + filename;
		struct stat st;
		if (stat(fullname.c_str(), &st) == -1)
			continue;
		if ((st.st_mode & S_IFDIR) != 0)
			continue;

		// wildcard matching
		if (!FNMatch(filename, Wildcard)) continue;

		// Add the file to the array
		array->Resize(array->GetSize() + 1);
		((string*)(array->At(array->GetSize() - 1)))->assign(filename);
	}
	closedir(dir);
	#endif

	return array;
}

CScriptArray* FindDirectories(const string& path) {
	// Obtain a pointer to the engine
	asIScriptContext* ctx = asGetActiveContext();
	asIScriptEngine* engine = ctx->GetEngine();

	// TODO: This assumes that CScriptArray was already registered
	asITypeInfo* arrayType = get_array_type("array<string>");

	// Create the array object
	CScriptArray* array = CScriptArray::Create(arrayType);

	#if defined(_WIN32)
	// Windows uses UTF16 so it is necessary to convert the string
	std::wstring bufUTF16;
	UnicodeConverter::toUTF16(path, bufUTF16);

	WIN32_FIND_DATAW ffd;
	HANDLE hFind = FindFirstFileExW(bufUTF16.c_str(), FindExInfoStandard, &ffd, FindExSearchNameMatch, NULL, FIND_FIRST_EX_LARGE_FETCH);
	if (INVALID_HANDLE_VALUE == hFind)
		return array;

	do {
		// Skip files
		if (!(ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
			continue;

		// Convert the file name back to UTF8
		char bufUTF8[1024];
		WideCharToMultiByte(CP_UTF8, 0, ffd.cFileName, -1, bufUTF8, 1024, 0, 0);

		if (strcmp(bufUTF8, ".") == 0 || strcmp(bufUTF8, "..") == 0)
			continue;

		// Add the dir to the array
		array->Resize(array->GetSize() + 1);
		((string*)(array->At(array->GetSize() - 1)))->assign(bufUTF8);
	} while (FindNextFileW(hFind, &ffd) != 0);

	FindClose(hFind);
	#else
	int wildcard = path.rfind('/');
	if (wildcard == std::string::npos) wildcard = path.rfind('\\');
	string currentPath = path;
	string Wildcard = "*";
	if (wildcard != std::string::npos) {
		currentPath = path.substr(0, wildcard + 1);
		Wildcard = path.substr(wildcard + 1);
	} else {
		currentPath = "./";
		Wildcard = path;
	}
	dirent* ent = 0;
	DIR* dir = opendir(currentPath.c_str());
	if (!dir) return array;
	while ((ent = readdir(dir)) != NULL) {
		const string filename = ent->d_name;

		// Skip . and ..
		if (filename[0] == '.')
			continue;

		// Skip files
		string fullname = currentPath + filename;
		struct stat st;
		if (stat(fullname.c_str(), &st) == -1)
			continue;
		if ((st.st_mode & S_IFDIR) == 0)
			continue;

		// wildcard matching
		if (!FNMatch(filename, Wildcard)) continue;

		// Add the dir to the array
		array->Resize(array->GetSize() + 1);
		((string*)(array->At(array->GetSize() - 1)))->assign(filename);
	}
	closedir(dir);
	#endif

	return array;
}

// Poco::Glob has no recursive wildcard: to it "**" is the same as "*", so a script had to write its own directory walk to list a tree. The functions below give glob() a "**" path segment that matches zero or more directories, and hand everything else to Poco.
static bool glob_is_separator(char c) {
	#ifdef _WIN32
	if (c == '\\') return true;
	#endif
	return c == '/';
}
// Position of the first path segment that is exactly "**", or npos.
static size_t glob_find_recursive_segment(const string& pattern) {
	for (size_t i = 0; i + 1 < pattern.size(); i++) {
		if (pattern[i] != '*' || pattern[i + 1] != '*') continue;
		bool starts_segment = i == 0 || glob_is_separator(pattern[i - 1]);
		bool ends_segment = i + 2 == pattern.size() || glob_is_separator(pattern[i + 2]);
		if (starts_segment && ends_segment) return i;
	}
	return string::npos;
}
// Adds every directory below base (written as base + name + "/") to dirs. The depth limit stops a symbolic link loop when GLOB_FOLLOW_SYMLINKS is given.
static void glob_walk_directories(const string& base, int options, set<string>& dirs, int depth) {
	if (depth > 32) return;
	try {
		for (DirectoryIterator it(base.empty() ? string(".") : base), end; it != end; ++it) {
			const string& name = it.name();
			if ((options & Glob::GLOB_DOT_SPECIAL) && !name.empty() && name[0] == '.') continue;
			if (it->isLink() && !(options & Glob::GLOB_FOLLOW_SYMLINKS)) continue;
			if (!it->isDirectory()) continue;
			string sub = base + name + "/";
			if (dirs.insert(sub).second) glob_walk_directories(sub, options, dirs, depth + 1);
		}
	} catch (Exception&) {}
}
static void glob_expand(const string& pattern, int options, set<string>& files) {
	size_t recursive = glob_find_recursive_segment(pattern);
	if (recursive == string::npos) {
		Glob::glob(pattern, files, options);
		return;
	}
	string prefix = pattern.substr(0, recursive); // Empty or ending with a separator.
	string rest = pattern.substr(recursive + 2);
	while (!rest.empty() && glob_is_separator(rest[0])) rest.erase(0, 1);
	if (rest.empty()) rest = "*"; // A trailing "**" lists everything in the tree.
	set<string> bases;
	if (prefix.find_first_of("*?[") == string::npos) bases.insert(prefix);
	else {
		set<string> matches;
		glob_expand(prefix.substr(0, prefix.size() - 1), options, matches);
		for (const string& m : matches) {
			try {
				if (File(m).isDirectory()) bases.insert(m + "/");
			} catch (Exception&) {}
		}
	}
	set<string> dirs;
	for (const string& base : bases) {
		dirs.insert(base); // "**" also matches zero directories.
		glob_walk_directories(base, options, dirs, 0);
	}
	for (const string& dir : dirs) {
		try {
			glob_expand(dir + rest, options, files);
		} catch (Exception&) {} // One unreadable directory should not empty the whole result.
	}
}

CScriptArray* script_glob(const string& pattern, int options) {
	// Expected to have been called from a script.
	CScriptArray* array = CScriptArray::Create(get_array_type("array<string>"));
	set<string> files;
	try {
		glob_expand(pattern, options, files);
		array->Reserve(files.size());
		for (const std::string& path : files) array->InsertLast((void*)&path);
	} catch(Exception&) {}
	return array;
}
bool DirectoryExists(const string& path) {
	try {
		File f(path);
		if (f.exists() && f.isDirectory()) return true;
	} catch(Exception& e) {}
	#ifdef __ANDROID__
	SDL_PathInfo info;
	if (android_asset_info(path, info)) return info.type == SDL_PATHTYPE_DIRECTORY;
	#endif
	return false;
}

bool FileExists(const string& path) {
	#ifdef _WIN32
	// Windows uses UTF16 so it is necessary to convert the string
	std::wstring bufUTF16;
	UnicodeConverter::toUTF16(path, bufUTF16);

	// Check if the path exists and is a directory
	DWORD attrib = GetFileAttributesW(bufUTF16.c_str());
	if (attrib == INVALID_FILE_ATTRIBUTES || (attrib & FILE_ATTRIBUTE_DIRECTORY))
		return false;
	return true;
	#else
	// Check if the path exists and is a file
	struct stat st;
	if (stat(path.c_str(), &st) == -1) {
		#ifdef __ANDROID__
		SDL_PathInfo info;
		if (android_asset_info(path, info)) return info.type == SDL_PATHTYPE_FILE;
		#endif
		return false;
	}
	if ((st.st_mode & S_IFDIR) != 0)
		return false;
	return true;
	#endif
	return false;
}

#ifdef __ANDROID__
// Files bundled with #pragma asset live inside the APK, where stat() cannot see them, while file_get_contents (SDL_IOFromFile) reads them fine: a script asking "does it exist?" before reading got false for a file it could read. SDL_GetPathInfo also looks in the APK's assets for a relative path the filesystem doesn't have. One limit comes from Android: an asset directory that holds only subdirectories is reported as missing, because the asset manager only lists files.
static bool android_asset_info(const string& path, SDL_PathInfo& info) {
	string p = path;
	while (p.size() > 1 && p[0] == '.' && p[1] == '/') p.erase(0, 2);
	if (p.empty() || p[0] == '/') return false;
	return SDL_GetPathInfo(p.c_str(), &info);
}
#endif

asINT64 FileGetSize(const string& path) {
	#if defined(_WIN32)
	// Windows uses UTF16 so it is necessary to convert the string
	std::wstring bufUTF16;
	UnicodeConverter::toUTF16(path, bufUTF16);

	// Get the size of the file
	WIN32_FILE_ATTRIBUTE_DATA attrs;
	if (!GetFileAttributesExW(bufUTF16.c_str(), GetFileExInfoStandard, &attrs))
		return -1;
	LARGE_INTEGER size;
	size.HighPart = attrs.nFileSizeHigh;
	size.LowPart = attrs.nFileSizeLow;
	return size.QuadPart;
	#else
	// Get the size of the file
	struct stat st;
	if (stat(path.c_str(), &st) == -1) {
		#ifdef __ANDROID__
		SDL_PathInfo info;
		if (android_asset_info(path, info) && info.type == SDL_PATHTYPE_FILE) return asINT64(info.size);
		#endif
		return -1;
	}
	return asINT64(st.st_size);
	#endif
}

bool DirectoryCreate(const string& path) {
	try {
		Poco::File(path).createDirectories();
	} catch (Poco::Exception& e) {
		return false;
	}
	return true;
}

bool DirectoryDelete(const string& path, bool recursive) {
	try {
		File(path).remove(recursive);
		return true;
	} catch(Exception& e) { return false; }
}

bool FileDelete(const string& path) {
	return DirectoryDelete(path, false);
}

bool FileCopy(const string& source, const string& target, bool overwrite) {
	try {
		File(source).copyTo(target, !overwrite? File::OPT_FAIL_ON_OVERWRITE : 0);
		return true;
	} catch(Exception& e) { return false; }
}

bool FileMove(const string& source, const string& target, bool overwrite) {
	try {
		File(source).renameTo(target, File::OPT_FAIL_ON_OVERWRITE);
		return true;
	} catch(Exception& e) { return false; }
}

Timestamp FileGetCreated(const string& path) {
	return File(path).created();
}

Timestamp FileGetModified(const string& path) {
	return File(path).getLastModified();
}

std::string get_preferences_path(const std::string& org, const std::string& app) {
	char* p = SDL_GetPrefPath(org.c_str(), app.c_str());
	if (!p) return "";
	std::string result = p;
	SDL_free(p);
	return result;
}
std::string file_get_contents(const std::string& filename) {
	SDL_IOStream* stream = SDL_IOFromFile(filename.c_str(), "rb");
	if (!stream) return ""; // sigh we really need to figure out a get_last_error situation or something here.
	std::array<char, 4096> buffer;
	std::string result;
	Sint64 size;
	while ((size = SDL_ReadIO(stream, buffer.data(), buffer.size())) > 0) result.append(buffer.begin(), buffer.begin() + size);
	SDL_CloseIO(stream);
	return result;
}
bool file_put_contents(const std::string& filename, const std::string& contents, bool append) {
	SDL_IOStream* stream = SDL_IOFromFile(filename.c_str(), append? "ab" : "wb");
	if (!stream) return false;
	bool result = SDL_WriteIO(stream, contents.data(), contents.size()) == contents.size();
	SDL_CloseIO(stream);
	return result;
}

bool FileTouch(const string& filePath, const Timestamp& newTime) {
	try {
		Poco::File file(filePath);
		if (!file.exists()) return false;
		file.setLastModified(newTime);
		return true;
	} catch (...) {
		return false;
	}
}

void RegisterScriptFileSystemFunctions(asIScriptEngine* engine) {
	engine->RegisterEnum("glob_options");
	engine->RegisterEnumValue("glob_options", "GLOB_DEFAULT", Glob::GLOB_DEFAULT);
	engine->RegisterEnumValue("glob_options", "GLOB_IGNORE_HIDDEN", Glob::GLOB_DOT_SPECIAL);
	engine->RegisterEnumValue("glob_options", "GLOB_FOLLOW_SYMLINKS", Glob::GLOB_FOLLOW_SYMLINKS);
	engine->RegisterEnumValue("glob_options", "GLOB_CASELESS", Glob::GLOB_CASELESS);
	engine->RegisterGlobalFunction("bool directory_exists(const string& in path)", asFUNCTION(DirectoryExists), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool directory_create(const string& in path)", asFUNCTION(DirectoryCreate), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool directory_delete(const string& in path, bool recursive = true)", asFUNCTION(DirectoryDelete), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool file_exists(const string& in path)", asFUNCTION(FileExists), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool file_delete(const string& in path)", asFUNCTION(FileDelete), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool file_copy(const string& in source, const string& in destination, bool overwrite)", asFUNCTION(FileCopy), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool file_hard_link(const string& in source, const string&in destination)", asFUNCTION(FileHardLink), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool file_move(const string& in source, const string& in destination)", asFUNCTION(FileMove), asCALL_CDECL);
	engine->RegisterGlobalFunction("string[]@ find_directories(const string& in pattern)", asFUNCTION(FindDirectories), asCALL_CDECL);
	engine->RegisterGlobalFunction("string[]@ find_files(const string& in pattern)", asFUNCTION(FindFiles), asCALL_CDECL);
	engine->RegisterGlobalFunction("string[]@ glob(const string& in pattern, glob_options options = GLOB_DEFAULT)", asFUNCTION(script_glob), asCALL_CDECL);
	engine->RegisterGlobalFunction("int64 file_get_size(const string& in path)", asFUNCTION(FileGetSize), asCALL_CDECL);
	engine->RegisterGlobalFunction("timestamp file_get_date_created(const string& in path)", asFUNCTION(FileGetCreated), asCALL_CDECL);
	engine->RegisterGlobalFunction("timestamp file_get_date_modified(const string& in path)", asFUNCTION(FileGetModified), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool fnmatch(const string& in text, const string& in pattern)", asFUNCTION(FNMatch), asCALL_CDECL);
	engine->RegisterGlobalFunction("string get_preferences_path(const string&in company_name, const string&in application_name)", asFUNCTION(get_preferences_path), asCALL_CDECL);
	engine->RegisterGlobalFunction("string DIRECTORY_PREFERENCES(const string&in company_name, const string&in application_name)", asFUNCTION(get_preferences_path), asCALL_CDECL);
	engine->RegisterGlobalFunction("string file_get_contents(const string&in filename)", asFUNCTION(file_get_contents), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool file_put_contents(const string&in filename, const string&in contents, bool append = false)", asFUNCTION(file_put_contents), asCALL_CDECL);
	engine->RegisterGlobalFunction("bool file_touch(const string& in path, const timestamp& in new_time = timestamp())", asFUNCTION(FileTouch), asCALL_CDECL);
}
