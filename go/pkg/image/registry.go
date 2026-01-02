package image

import (
	"context"
	"io"
	"net/http"
	"os"
	"strings"
	
	"github.com/narayan/tinydocker/pkg/util"
)

// Pull pulls an image from a URL or imports from local tar
func Pull(ctx context.Context, imageRef, localName string) error {
	mgr := NewManager()
	
	if isURL(imageRef) {
		// Download to temporary location
		tempPath := "/tmp/tinydocker_image_" + localName + ".tar"
		
		if err := download(ctx, imageRef, tempPath); err != nil {
			return err
		}
		defer os.Remove(tempPath)
		
		return mgr.Import(ctx, tempPath, localName)
	}
	
	// Assume it's a local tar file
	return mgr.Import(ctx, imageRef, localName)
}

func isURL(ref string) bool {
	return strings.HasPrefix(ref, "http://") || strings.HasPrefix(ref, "https://")
}

func download(ctx context.Context, url, destPath string) error {
	util.Infof("Downloading %s...", url)
	
	req, err := http.NewRequestWithContext(ctx, "GET", url, nil)
	if err != nil {
		return util.WrapError(err, "create_request", url)
	}
	
	resp, err := http.DefaultClient.Do(req)
	if err != nil {
		return util.WrapError(err, "download", url)
	}
	defer resp.Body.Close()
	
	if resp.StatusCode != http.StatusOK {
		return util.NewError(util.ErrTypeImage, "download", url, 
			util.NewError(util.ErrTypeGeneric, "http_status", "", nil))
	}
	
	out, err := os.Create(destPath)
	if err != nil {
		return util.WrapError(err, "create_file", destPath)
	}
	defer out.Close()
	
	_, err = io.Copy(out, resp.Body)
	return err
}

