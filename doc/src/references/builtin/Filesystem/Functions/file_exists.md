# file_exists
Check for the existence of a particular file.

`bool file_exists(const string&in file_path);`

## Arguments:
* const string&in file_path: the path to the file to query.

## Returns:
bool: true if the file exists, false otherwise.

## Remarks:
On Android, files bundled with `#pragma asset` live inside the APK rather than on the filesystem. A relative path that is not found on the filesystem is also looked up among those bundled files, so this function agrees with file_get_contents about what can be read.
