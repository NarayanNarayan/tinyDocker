#ifndef REGISTRY_H
#define REGISTRY_H

/* Simple registry support - downloads from HTTP/local sources */

/* Pull image from URL or local tar */
int registry_pull(const char *image_ref, const char *local_name);

/* Download file from URL */
int registry_download(const char *url, const char *dest_path);

/* Check if reference is a URL */
bool registry_is_url(const char *ref);

#endif /* REGISTRY_H */

