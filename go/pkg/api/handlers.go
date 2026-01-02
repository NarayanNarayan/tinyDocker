package api

import (
	"context"
	"encoding/json"
	"fmt"
	"net/http"
	"time"
	
	"github.com/gorilla/mux"
	"github.com/narayan/tinydocker/pkg/image"
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/narayan/tinydocker/pkg/util"
)

// Container handlers

func (s *Server) listContainers(w http.ResponseWriter, r *http.Request) {
	containers := s.manager.List()
	
	result := make([]map[string]interface{}, 0, len(containers))
	for _, c := range containers {
		result = append(result, map[string]interface{}{
			"id":         c.ID,
			"name":       c.Name,
			"image":      c.Image,
			"state":      c.State,
			"created":    c.Created,
			"ip_address": c.IPAddress,
		})
	}
	
	jsonResponse(w, result, http.StatusOK)
}

func (s *Server) createContainer(w http.ResponseWriter, r *http.Request) {
	var req struct {
		Name    string            `json:"name"`
		Image   string            `json:"image"`
		Command string            `json:"command"`
		Args    []string          `json:"args"`
		Env     map[string]string `json:"env"`
	}
	
	if err := json.NewDecoder(r.Body).Decode(&req); err != nil {
		errorResponse(w, "Invalid request body", http.StatusBadRequest)
		return
	}
	
	if req.Name == "" || req.Image == "" {
		errorResponse(w, "Name and image are required", http.StatusBadRequest)
		return
	}
	
	config := runtime.DefaultConfig()
	config.Name = req.Name
	config.Image = req.Image
	config.Command = req.Command
	config.Args = req.Args
	
	// Add environment variables
	for k, v := range req.Env {
		config.AddEnv(k, v)
	}
	
	ctx := context.Background()
	container, err := s.manager.Create(ctx, config)
	if err != nil {
		errorResponse(w, err.Error(), http.StatusInternalServerError)
		return
	}
	
	jsonResponse(w, map[string]interface{}{
		"id":      container.ID,
		"name":    container.Name,
		"message": "Container created successfully",
	}, http.StatusCreated)
}

func (s *Server) startContainer(w http.ResponseWriter, r *http.Request) {
	vars := mux.Vars(r)
	id := vars["id"]
	
	ctx := context.Background()
	if err := s.manager.Start(ctx, id); err != nil {
		errorResponse(w, err.Error(), http.StatusInternalServerError)
		return
	}
	
	jsonResponse(w, map[string]string{"message": "Container started"}, http.StatusOK)
}

func (s *Server) stopContainer(w http.ResponseWriter, r *http.Request) {
	vars := mux.Vars(r)
	id := vars["id"]
	
	ctx := context.Background()
	if err := s.manager.Stop(ctx, id); err != nil {
		errorResponse(w, err.Error(), http.StatusInternalServerError)
		return
	}
	
	jsonResponse(w, map[string]string{"message": "Container stopped"}, http.StatusOK)
}

func (s *Server) getContainer(w http.ResponseWriter, r *http.Request) {
	vars := mux.Vars(r)
	id := vars["id"]
	
	container, err := s.manager.Get(id)
	if err != nil {
		errorResponse(w, err.Error(), http.StatusNotFound)
		return
	}
	
	jsonResponse(w, map[string]interface{}{
		"id":         container.ID,
		"name":       container.Name,
		"image":      container.Image,
		"state":      container.State,
		"pid":        container.PID,
		"created":    container.Created,
		"started":    container.Started,
		"ip_address": container.IPAddress,
		"rootfs":     container.RootFS,
	}, http.StatusOK)
}

func (s *Server) removeContainer(w http.ResponseWriter, r *http.Request) {
	vars := mux.Vars(r)
	id := vars["id"]
	
	force := r.URL.Query().Get("force") == "true"
	
	ctx := context.Background()
	if err := s.manager.Remove(ctx, id, force); err != nil {
		errorResponse(w, err.Error(), http.StatusInternalServerError)
		return
	}
	
	jsonResponse(w, map[string]string{"message": "Container removed"}, http.StatusOK)
}

// Image handlers

func (s *Server) listImages(w http.ResponseWriter, r *http.Request) {
	imgMgr := image.NewManager()
	images, err := imgMgr.List()
	if err != nil {
		errorResponse(w, err.Error(), http.StatusInternalServerError)
		return
	}
	
	result := make([]map[string]interface{}, 0, len(images))
	for _, img := range images {
		result = append(result, map[string]interface{}{
			"id":      img.ID,
			"name":    img.Name,
			"created": img.Created,
			"size":    img.Size,
		})
	}
	
	jsonResponse(w, result, http.StatusOK)
}

func (s *Server) pullImage(w http.ResponseWriter, r *http.Request) {
	var req struct {
		URL  string `json:"url"`
		Name string `json:"name"`
	}
	
	if err := json.NewDecoder(r.Body).Decode(&req); err != nil {
		errorResponse(w, "Invalid request body", http.StatusBadRequest)
		return
	}
	
	ctx := context.Background()
	if err := image.Pull(ctx, req.URL, req.Name); err != nil {
		errorResponse(w, err.Error(), http.StatusInternalServerError)
		return
	}
	
	jsonResponse(w, map[string]string{"message": "Image pulled successfully"}, http.StatusOK)
}

// System handlers

func (s *Server) version(w http.ResponseWriter, r *http.Request) {
	jsonResponse(w, map[string]string{
		"version":    "0.1.0",
		"api_version": "1.0",
		"go_version":  "1.21",
	}, http.StatusOK)
}

func (s *Server) info(w http.ResponseWriter, r *http.Request) {
	containers := s.manager.List()
	running := 0
	stopped := 0
	
	for _, c := range containers {
		if c.State == runtime.StateRunning {
			running++
		} else {
			stopped++
		}
	}
	
	jsonResponse(w, map[string]interface{}{
		"containers":         len(containers),
		"containers_running": running,
		"containers_stopped": stopped,
		"server_time":        time.Now(),
	}, http.StatusOK)
}

func (s *Server) events(w http.ResponseWriter, r *http.Request) {
	// Server-Sent Events for streaming
	w.Header().Set("Content-Type", "text/event-stream")
	w.Header().Set("Cache-Control", "no-cache")
	w.Header().Set("Connection", "keep-alive")
	
	flusher, ok := w.(http.Flusher)
	if !ok {
		errorResponse(w, "Streaming not supported", http.StatusInternalServerError)
		return
	}
	
	eventCh := s.manager.Events()
	ctx := r.Context()
	
	util.Debug("Client connected to event stream")
	
	for {
		select {
		case event := <-eventCh:
			data, _ := json.Marshal(map[string]interface{}{
				"type":      event.Type,
				"container": event.Container.Name,
				"timestamp": event.Timestamp,
				"message":   event.Message,
			})
			
			fmt.Fprintf(w, "data: %s\n\n", data)
			flusher.Flush()
			
		case <-ctx.Done():
			util.Debug("Client disconnected from event stream")
			return
		}
	}
}

