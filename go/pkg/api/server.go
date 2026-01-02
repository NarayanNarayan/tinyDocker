package api

import (
	"context"
	"encoding/json"
	"net/http"
	"time"
	
	"github.com/gorilla/mux"
	"github.com/narayan/tinydocker/pkg/runtime"
	"github.com/narayan/tinydocker/pkg/util"
)

// Server is the HTTP API server
type Server struct {
	router  *mux.Router
	manager *runtime.Manager
	addr    string
	server  *http.Server
}

// NewServer creates a new API server
func NewServer(addr string, manager *runtime.Manager) *Server {
	s := &Server{
		router:  mux.NewRouter(),
		manager: manager,
		addr:    addr,
	}
	
	s.setupRoutes()
	
	return s
}

func (s *Server) setupRoutes() {
	// Container routes
	s.router.HandleFunc("/containers", s.listContainers).Methods("GET")
	s.router.HandleFunc("/containers/create", s.createContainer).Methods("POST")
	s.router.HandleFunc("/containers/{id}/start", s.startContainer).Methods("POST")
	s.router.HandleFunc("/containers/{id}/stop", s.stopContainer).Methods("POST")
	s.router.HandleFunc("/containers/{id}", s.getContainer).Methods("GET")
	s.router.HandleFunc("/containers/{id}", s.removeContainer).Methods("DELETE")
	
	// Image routes
	s.router.HandleFunc("/images", s.listImages).Methods("GET")
	s.router.HandleFunc("/images/pull", s.pullImage).Methods("POST")
	
	// System routes
	s.router.HandleFunc("/version", s.version).Methods("GET")
	s.router.HandleFunc("/info", s.info).Methods("GET")
	
	// Events route
	s.router.HandleFunc("/events", s.events).Methods("GET")
}

// Start starts the API server
func (s *Server) Start() error {
	s.server = &http.Server{
		Addr:         s.addr,
		Handler:      s.router,
		ReadTimeout:  30 * time.Second,
		WriteTimeout: 30 * time.Second,
	}
	
	util.Infof("API server listening on %s", s.addr)
	return s.server.ListenAndServe()
}

// Shutdown gracefully shuts down the server
func (s *Server) Shutdown(ctx context.Context) error {
	if s.server != nil {
		return s.server.Shutdown(ctx)
	}
	return nil
}

// Response helpers
func jsonResponse(w http.ResponseWriter, data interface{}, status int) {
	w.Header().Set("Content-Type", "application/json")
	w.WriteHeader(status)
	json.NewEncoder(w).Encode(data)
}

func errorResponse(w http.ResponseWriter, message string, status int) {
	jsonResponse(w, map[string]string{"error": message}, status)
}

