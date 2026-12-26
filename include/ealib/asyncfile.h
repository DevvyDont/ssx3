#ifndef EALIB_ASYNCFILE_H
#define EALIB_ASYNCFILE_H

// Files that load in the background (EA's hlafile.cpp). A load returns its handle, 0 when the file cannot be opened;
// ASYNCFILE_release ends it and gives the block and its size (either pointer may be 0).
#ifdef __cplusplus
extern "C" {
#endif
int ASYNCFILE_load(const char* name, int memType);
int ASYNCFILE_loadat(const char* name, void* address, int maxSize);
int ASYNCFILE_getstatus(int handle);            // eAsyncFileResult (ealib/hlafile.h)
int ASYNCFILE_cancel(int handle);
int ASYNCFILE_release(int handle, void** address, int* size);
#ifdef __cplusplus
}
#endif

#endif /* EALIB_ASYNCFILE_H */
