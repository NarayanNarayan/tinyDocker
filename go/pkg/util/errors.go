package util

import (
	"fmt"
)

// ErrorType represents the type of error
type ErrorType string

const (
	// ErrTypeGeneric is a generic error
	ErrTypeGeneric ErrorType = "generic"
	// ErrTypeContainer is a container-related error
	ErrTypeContainer ErrorType = "container"
	// ErrTypeImage is an image-related error
	ErrTypeImage ErrorType = "image"
	// ErrTypeNetwork is a network-related error
	ErrTypeNetwork ErrorType = "network"
	// ErrTypeStorage is a storage-related error
	ErrTypeStorage ErrorType = "storage"
	// ErrTypeNamespace is a namespace-related error
	ErrTypeNamespace ErrorType = "namespace"
	// ErrTypeCgroup is a cgroup-related error
	ErrTypeCgroup ErrorType = "cgroup"
	// ErrTypeNotFound is a not found error
	ErrTypeNotFound ErrorType = "not_found"
	// ErrTypeAlreadyExists is an already exists error
	ErrTypeAlreadyExists ErrorType = "already_exists"
)

// Error represents a TinyDocker error
type Error struct {
	Type      ErrorType
	Operation string
	Resource  string
	Cause     error
}

// Error returns the error string
func (e *Error) Error() string {
	if e.Resource != "" {
		return fmt.Sprintf("[%s] %s failed for %s: %v", e.Type, e.Operation, e.Resource, e.Cause)
	}
	return fmt.Sprintf("[%s] %s failed: %v", e.Type, e.Operation, e.Cause)
}

// Unwrap returns the underlying error
func (e *Error) Unwrap() error {
	return e.Cause
}

// NewError creates a new error
func NewError(errType ErrorType, operation, resource string, cause error) error {
	return &Error{
		Type:      errType,
		Operation: operation,
		Resource:  resource,
		Cause:     cause,
	}
}

// WrapError wraps an error with context
func WrapError(err error, operation, resource string) error {
	if err == nil {
		return nil
	}
	
	// If already our error type, just return it
	if _, ok := err.(*Error); ok {
		return err
	}
	
	return &Error{
		Type:      ErrTypeGeneric,
		Operation: operation,
		Resource:  resource,
		Cause:     err,
	}
}

// IsNotFound checks if error is not found
func IsNotFound(err error) bool {
	if e, ok := err.(*Error); ok {
		return e.Type == ErrTypeNotFound
	}
	return false
}

// IsAlreadyExists checks if error is already exists
func IsAlreadyExists(err error) bool {
	if e, ok := err.(*Error); ok {
		return e.Type == ErrTypeAlreadyExists
	}
	return false
}
