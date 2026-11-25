import errno
import json
import os
import stat
from http import HTTPStatus
from urllib.parse import parse_qs


def folder_parts(query):
    params = parse_qs(query, keep_blank_values=True, strict_parsing=True, errors="strict")
    folders = params.get("folder", [""])
    if len(folders) != 1 or any(key != "folder" for key in params):
        raise ValueError
    parts = folders[0].split("/") if folders[0] else []
    if any(part in ("", ".", "..") or "\x00" in part for part in parts):
        raise ValueError
    return parts


def list_entries(parts):
    # The server starts each script in its CGI directory, beside uploads.
    flags = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW
    folder_fd = os.open("../uploads", flags)
    try:
        for part in parts:
            child_fd = os.open(part, flags, dir_fd=folder_fd)
            os.close(folder_fd)
            folder_fd = child_fd

        entries = []
        with os.scandir(folder_fd) as children:
            for child in children:
                try:
                    info = child.stat(follow_symlinks=False)
                except FileNotFoundError:
                    continue  # An upload was removed during the listing.
                if stat.S_ISDIR(info.st_mode):
                    entries.append({"name": child.name, "kind": "directory", "size": None})
                elif stat.S_ISREG(info.st_mode):
                    entries.append({"name": child.name, "kind": "file", "size": info.st_size})
        return sorted(entries, key=lambda entry: (entry["kind"] != "directory", entry["name"]))
    finally:
        os.close(folder_fd)


def respond(status, payload):
    print(f"Status: {status.value} {status.phrase}")
    print("Content-Type: application/json; charset=utf-8")
    print("Cache-Control: no-store")
    if status == HTTPStatus.METHOD_NOT_ALLOWED:
        print("Allow: GET")
    print()
    print(json.dumps(payload))


def main():
    if os.environ.get("REQUEST_METHOD") != "GET":
        respond(HTTPStatus.METHOD_NOT_ALLOWED, {"error": "Use GET to list uploads."})
        return
    try:
        parts = folder_parts(os.environ.get("QUERY_STRING", ""))
        entries = list_entries(parts)
    except ValueError:
        respond(HTTPStatus.BAD_REQUEST, {"error": "Invalid folder."})
    except PermissionError:
        respond(HTTPStatus.FORBIDDEN, {"error": "Access to this folder is denied."})
    except OSError as error:
        if error.errno in (errno.ENOENT, errno.ENOTDIR, errno.ELOOP):
            respond(HTTPStatus.NOT_FOUND, {"error": "Folder not found."})
        elif error.errno == errno.ENAMETOOLONG:
            respond(HTTPStatus.BAD_REQUEST, {"error": "Folder name is too long."})
        else:
            respond(HTTPStatus.INTERNAL_SERVER_ERROR, {"error": "Could not list uploads."})
    else:
        respond(HTTPStatus.OK, {"entries": entries})


if __name__ == "__main__":
    main()
