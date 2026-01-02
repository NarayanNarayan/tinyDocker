package image

import (
	"archive/tar"
	"compress/gzip"
	"context"
	"crypto/sha256"
	"encoding/json"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"time"
	
	"github.com/narayan/tinydocker/pkg/util"
)

const (
	// ImagesDir is the directory for storing images
	ImagesDir = "/var/lib/tinydocker/images"
)

// Image represents a container image
type Image struct {
	Name      string    `json:"name"`
	ID        string    `json:"id"`
	Layers    []string  `json:"layers"`
	Size      int64     `json:"size"`
	Created   time.Time `json:"created"`
	RootFSPath string   `json:"rootfs_path"`
}

// Manager manages container images
type Manager struct {
	store string
}

// NewManager creates a new image manager
func NewManager() *Manager {
	return &Manager{store: ImagesDir}
}

// Init initializes the image system
func (m *Manager) Init() error {
	// Create images directory structure
	if err := util.MkdirAll(m.store, 0755); err != nil {
		return err
	}
	
	layersDir := filepath.Join(m.store, "layers")
	if err := util.MkdirAll(layersDir, 0755); err != nil {
		return err
	}
	
	util.Info("Image system initialized")
	return nil
}

// Import imports an image from a tar archive
func (m *Manager) Import(ctx context.Context, tarPath, name string) error {
	util.Infof("Importing image from %s as %s", tarPath, name)
	
	imagePath := filepath.Join(m.store, name)
	if err := util.MkdirAll(imagePath, 0755); err != nil {
		return err
	}
	
	// Extract tar
	rootfsPath := filepath.Join(imagePath, "rootfs")
	if err := util.MkdirAll(rootfsPath, 0755); err != nil {
		return err
	}
	
	if err := m.extractTar(tarPath, rootfsPath); err != nil {
		return err
	}
	
	// Create manifest
	manifest := &Image{
		Name:       name,
		ID:         m.generateID(name),
		Created:    time.Now(),
		RootFSPath: rootfsPath,
	}
	
	manifestPath := filepath.Join(imagePath, "manifest.json")
	return m.saveManifest(manifestPath, manifest)
}

// CreateFromRootFS creates an image from a rootfs directory
func (m *Manager) CreateFromRootFS(ctx context.Context, rootfsPath, name string) error {
	imagePath := filepath.Join(m.store, name)
	if err := util.MkdirAll(imagePath, 0755); err != nil {
		return err
	}
	
	destRootfs := filepath.Join(imagePath, "rootfs")
	
	// Copy rootfs
	if err := m.copyDir(rootfsPath, destRootfs); err != nil {
		return err
	}
	
	// Create manifest
	manifest := &Image{
		Name:       name,
		ID:         m.generateID(name),
		Created:    time.Now(),
		RootFSPath: destRootfs,
	}
	
	manifestPath := filepath.Join(imagePath, "manifest.json")
	return m.saveManifest(manifestPath, manifest)
}

// Get returns an image by name
func (m *Manager) Get(name string) (*Image, error) {
	imagePath := filepath.Join(m.store, name)
	if !util.FileExists(imagePath) {
		return nil, util.NewError(util.ErrTypeNotFound, "get_image", name, nil)
	}
	
	manifestPath := filepath.Join(imagePath, "manifest.json")
	return m.loadManifest(manifestPath)
}

// List returns all images
func (m *Manager) List() ([]*Image, error) {
	entries, err := os.ReadDir(m.store)
	if err != nil {
		return nil, util.WrapError(err, "list_images", "")
	}
	
	var images []*Image
	for _, entry := range entries {
		if entry.IsDir() && entry.Name() != "layers" {
			if img, err := m.Get(entry.Name()); err == nil {
				images = append(images, img)
			}
		}
	}
	
	return images, nil
}

// Remove removes an image
func (m *Manager) Remove(name string) error {
	imagePath := filepath.Join(m.store, name)
	if err := os.RemoveAll(imagePath); err != nil {
		return util.WrapError(err, "remove_image", name)
	}
	
	util.Infof("Removed image: %s", name)
	return nil
}

// Exists checks if an image exists
func (m *Manager) Exists(name string) bool {
	imagePath := filepath.Join(m.store, name, "rootfs")
	return util.FileExists(imagePath)
}

func (m *Manager) extractTar(tarPath, destPath string) error {
	f, err := os.Open(tarPath)
	if err != nil {
		return util.WrapError(err, "open_tar", tarPath)
	}
	defer f.Close()
	
	var reader io.Reader = f
	
	// Handle gzip compression
	if filepath.Ext(tarPath) == ".gz" || filepath.Ext(tarPath) == ".gzip" {
		gr, err := gzip.NewReader(f)
		if err != nil {
			return util.WrapError(err, "gzip_reader", tarPath)
		}
		defer gr.Close()
		reader = gr
	}
	
	tr := tar.NewReader(reader)
	
	for {
		header, err := tr.Next()
		if err == io.EOF {
			break
		}
		if err != nil {
			return util.WrapError(err, "read_tar", tarPath)
		}
		
		target := filepath.Join(destPath, header.Name)
		
		switch header.Typeflag {
		case tar.TypeDir:
			if err := os.MkdirAll(target, os.FileMode(header.Mode)); err != nil {
				return util.WrapError(err, "create_dir", target)
			}
		case tar.TypeReg:
			if err := os.MkdirAll(filepath.Dir(target), 0755); err != nil {
				return util.WrapError(err, "create_dir", filepath.Dir(target))
			}
			
			outFile, err := os.OpenFile(target, os.O_CREATE|os.O_WRONLY, os.FileMode(header.Mode))
			if err != nil {
				return util.WrapError(err, "create_file", target)
			}
			
			if _, err := io.Copy(outFile, tr); err != nil {
				outFile.Close()
				return util.WrapError(err, "write_file", target)
			}
			outFile.Close()
		}
	}
	
	return nil
}

func (m *Manager) copyDir(src, dst string) error {
	return filepath.Walk(src, func(path string, info os.FileInfo, err error) error {
		if err != nil {
			return err
		}
		
		relPath, err := filepath.Rel(src, path)
		if err != nil {
			return err
		}
		
		targetPath := filepath.Join(dst, relPath)
		
		if info.IsDir() {
			return os.MkdirAll(targetPath, info.Mode())
		}
		
		return m.copyFile(path, targetPath)
	})
}

func (m *Manager) copyFile(src, dst string) error {
	srcFile, err := os.Open(src)
	if err != nil {
		return err
	}
	defer srcFile.Close()
	
	if err := os.MkdirAll(filepath.Dir(dst), 0755); err != nil {
		return err
	}
	
	dstFile, err := os.Create(dst)
	if err != nil {
		return err
	}
	defer dstFile.Close()
	
	_, err = io.Copy(dstFile, srcFile)
	return err
}

func (m *Manager) generateID(name string) string {
	h := sha256.New()
	h.Write([]byte(name + time.Now().String()))
	return fmt.Sprintf("%x", h.Sum(nil))
}

func (m *Manager) saveManifest(path string, img *Image) error {
	data, err := json.MarshalIndent(img, "", "  ")
	if err != nil {
		return util.WrapError(err, "marshal_manifest", path)
	}
	
	return util.WriteFile(path, string(data))
}

func (m *Manager) loadManifest(path string) (*Image, error) {
	data, err := util.ReadFile(path)
	if err != nil {
		return nil, err
	}
	
	var img Image
	if err := json.Unmarshal([]byte(data), &img); err != nil {
		return nil, util.WrapError(err, "unmarshal_manifest", path)
	}
	
	return &img, nil
}

