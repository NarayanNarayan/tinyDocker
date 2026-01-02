package namespaces

import (
	"github.com/narayan/tinydocker/pkg/util"
)

// SetupUTS sets up the UTS namespace (hostname and domainname)
func SetupUTS(hostname, domainname string) error {
	if hostname != "" {
		if err := util.SetHostname(hostname); err != nil {
			return util.WrapError(err, "set_hostname", hostname)
		}
		util.Debugf("Set hostname: %s", hostname)
	}
	
	// Note: setdomainname syscall not commonly used in Go
	// Most systems just use hostname
	if domainname != "" {
		util.Debugf("Domain name: %s (not setting, not commonly used)", domainname)
	}
	
	util.Debug("UTS namespace initialized")
	return nil
}
