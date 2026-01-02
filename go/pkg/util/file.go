package util

import (
	"fmt"
	"os"
	"path/filepath"
)

// FileExists checks if a file or directory exists
func FileExists(path string) bool {
	_, err := os.Stat(path)
	return !os.IsNotExist(err)
}

// MkdirAll creates a directory and all parent directories
func MkdirAll(path string, perm os.FileMode) error {
	if err := os.MkdirAll(path, perm); err != nil {
		return WrapError(err, "mkdir", path)
	}
	return nil
}

// ReadFile reads a file and returns its contents
func ReadFile(path string) (string, error) {
	data, err := os.ReadFile(path)
	if err != nil {
		return "", WrapError(err, "read_file", path)
	}
	return string(data), nil
}

// WriteFile writes data to a file
func WriteFile(path, data string) error {
	if err := os.WriteFile(path, []byte(data), 0644); err != nil {
		return WrapError(err, "write_file", path)
	}
	return nil
}

// AppendFile appends data to a file
func AppendFile(path, data string) error {
	f, err := os.OpenFile(path, os.O_APPEND|os.O_CREATE|os.O_WRONLY, 0644)
	if err != nil {
		return WrapError(err, "open_file", path)
	}
	defer f.Close()
	
	if _, err := f.WriteString(data); err != nil {
		return WrapError(err, "write_file", path)
	}
	
	return nil
}

// RemoveFile removes a file or directory
func RemoveFile(path string) error {
	if err := os.RemoveAll(path); err != nil {
		return WrapError(err, "remove_file", path)
	}
	return nil
}

// CopyFile copies a file from src to dst
func CopyFile(src, dst string) error {
	data, err := os.ReadFile(src)
	if err != nil {
		return WrapError(err, "read_file", src)
	}
	
	if err := os.MkdirAll(filepath.Dir(dst), 0755); err != nil {
		return WrapError(err, "mkdir", filepath.Dir(dst))
	}
	
	if err := os.WriteFile(dst, data, 0644); err != nil {
		return WrapError(err, "write_file", dst)
	}
	
	return nil
}

// PathJoin joins path elements
func PathJoin(elem ...string) string {
	return filepath.Join(elem...)
}

// EnsureDir ensures a directory exists
func EnsureDir(path string) error {
	return MkdirAll(path, 0755)
}

// TempDir creates a temporary directory
func TempDir(prefix string) (string, error) {
	dir, err := os.MkdirTemp("", prefix)
	if err != nil {
		return "", WrapError(err, "create_temp_dir", prefix)
	}
	return dir, nil
}

// IsDir checks if path is a directory
func IsDir(path string) bool {
	info, err := os.Stat(path)
	if err != nil {
		return false
	}
	return info.IsDir()
}

// IsFile checks if path is a regular file
func IsFile(path string) bool {
	info, err := os.Stat(path)
	if err != nil {
		return false
	}
	return info.Mode().IsRegular()
}

// FileSize returns the size of a file
func FileSize(path string) (int64, error) {
	info, err := os.Stat(path)
	if err != nil {
		return 0, WrapError(err, "stat_file", path)
	}
	return info.Size(), nil
}

// ListDir lists files in a directory
func ListDir(path string) ([]string, error) {
	entries, err := os.ReadDir(path)
	if err != nil {
		return nil, WrapError(err, "list_dir", path)
	}
	
	var files []string
	for _, entry := range entries {
		files = append(files, entry.Name())
	}
	
	return files, nil
}

// CreateParentDirs creates parent directories for a file
func CreateParentDirs(path string) error {
	return MkdirAll(filepath.Dir(path), 0755)
}

// Chmod changes file permissions
func Chmod(path string, mode os.FileMode) error {
	if err := os.Chmod(path, mode); err != nil {
		return WrapError(err, "chmod", path)
	}
	return nil
}

// Chown changes file ownership
func Chown(path string, uid, gid int) error {
	if err := os.Chown(path, uid, gid); err != nil {
		return WrapError(err, "chown", path)
	}
	return nil
}

// Symlink creates a symbolic link
func Symlink(oldname, newname string) error {
	if err := os.Symlink(oldname, newname); err != nil {
		return WrapError(err, "symlink", fmt.Sprintf("%s -> %s", oldname, newname))
	}
	return nil
}

// Readlink reads the target of a symbolic link
func Readlink(name string) (string, error) {
	target, err := os.Readlink(name)
	if err != nil {
		return "", WrapError(err, "readlink", name)
	}
	return target, nil
}

