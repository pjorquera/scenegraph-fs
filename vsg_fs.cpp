#define FUSE_USE_VERSION 26

#include <fuse.h>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <sys/stat.h>

struct Node {
    std::string id;
    std::string name;
    std::string type;
};

static std::map<std::string, Node> g_nodes;

// Split "/nodes/root/name" -> ["nodes","root","name"]
static std::vector<std::string> splitPath(const std::string &path) {
    std::vector<std::string> parts;
    std::string tmp;
    for (char c : path) {
        if (c == '/') {
            if (!tmp.empty()) {
                parts.push_back(tmp);
                tmp.clear();
            }
        } else {
            tmp.push_back(c);
        }
    }
    if (!tmp.empty()) parts.push_back(tmp);
    return parts;
}

// For attribute file contents
static std::string getFileContent(const std::string &path) {
    auto parts = splitPath(path);

    // /nodes/<id>/name or /nodes/<id>/type
    if (parts.size() == 3 && parts[0] == "nodes") {
        const std::string &id   = parts[1];
        const std::string &attr = parts[2];

        auto it = g_nodes.find(id);
        if (it == g_nodes.end()) return "";

        if (attr == "name") {
            return it->second.name + "\n";
        } else if (attr == "type") {
            return it->second.type + "\n";
        }
    }
    return "";
}

// Write attribute content back to node
static int setFileContent(const std::string &path, const std::string &data) {
    auto parts = splitPath(path);

    if (parts.size() == 3 && parts[0] == "nodes") {
        const std::string &id   = parts[1];
        const std::string &attr = parts[2];

        auto it = g_nodes.find(id);
        if (it == g_nodes.end()) return -ENOENT;

        // Strip trailing newline(s) because echo usually adds one
        std::string trimmed = data;
        while (!trimmed.empty() &&
               (trimmed.back() == '\n' || trimmed.back() == '\r')) {
            trimmed.pop_back();
        }

        if (attr == "name") {
            it->second.name = trimmed;
            return 0;
        } else if (attr == "type") {
            it->second.type = trimmed;
            return 0;
        }
    }
    return -EACCES;
}

static int vsgfs_getattr(const char *cpath, struct stat *stbuf) {
    memset(stbuf, 0, sizeof(struct stat));
    std::string path(cpath);

    auto parts = splitPath(path);

    if (path == "/") {
        // root directory
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    if (parts.size() == 1 && parts[0] == "nodes") {
        // /nodes directory
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    if (parts.size() == 2 && parts[0] == "nodes") {
        // /nodes/<id> directory
        const std::string &id = parts[1];
        auto it = g_nodes.find(id);
        if (it == g_nodes.end()) return -ENOENT;

        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    }

    if (parts.size() == 3 && parts[0] == "nodes") {
        // /nodes/<id>/name or /nodes/<id>/type
        const std::string &id   = parts[1];
        const std::string &attr = parts[2];
        auto it = g_nodes.find(id);
        if (it == g_nodes.end()) return -ENOENT;

        if (attr == "name" || attr == "type") {
            std::string content = getFileContent(path);
            stbuf->st_mode = S_IFREG | 0644;
            stbuf->st_nlink = 1;
            stbuf->st_size = content.size();
            return 0;
        } else {
            return -ENOENT;
        }
    }

    return -ENOENT;
}

static int vsgfs_readdir(const char *cpath, void *buf, fuse_fill_dir_t filler,
                         off_t offset, struct fuse_file_info *fi) {
    (void) offset;
    (void) fi;
    std::string path(cpath);
    auto parts = splitPath(path);

    if (path == "/") {
        filler(buf, ".",  NULL, 0);
        filler(buf, "..", NULL, 0);
        // Top-level entry: "nodes"
        filler(buf, "nodes", NULL, 0);
        return 0;
    }

    if (parts.size() == 1 && parts[0] == "nodes") {
        filler(buf, ".",  NULL, 0);
        filler(buf, "..", NULL, 0);
        // List node IDs as subdirectories
        for (const auto &kv : g_nodes) {
            filler(buf, kv.first.c_str(), NULL, 0);
        }
        return 0;
    }

    if (parts.size() == 2 && parts[0] == "nodes") {
        // /nodes/<id> => list attribute files
        const std::string &id = parts[1];
        auto it = g_nodes.find(id);
        if (it == g_nodes.end()) return -ENOENT;

        filler(buf, ".",  NULL, 0);
        filler(buf, "..", NULL, 0);
        filler(buf, "name", NULL, 0);
        filler(buf, "type", NULL, 0);
        return 0;
    }

    return -ENOENT;
}

static int vsgfs_open(const char *cpath, struct fuse_file_info *fi) {
    std::string path(cpath);
    auto parts = splitPath(path);

    // Only allow open on files we know
    if (parts.size() == 3 && parts[0] == "nodes") {
        const std::string &id   = parts[1];
        const std::string &attr = parts[2];

        auto it = g_nodes.find(id);
        if (it == g_nodes.end()) return -ENOENT;

        if (attr == "name" || attr == "type") {
            return 0; // allow
        }
    }

    return -ENOENT;
}

static int vsgfs_read(const char *cpath, char *buf, size_t size,
                      off_t offset, struct fuse_file_info *fi) {
    (void) fi;
    std::string path(cpath);
    std::string content = getFileContent(path);

    if (content.empty()) {
        // Could be either empty or non-existent; check existence:
        auto parts = splitPath(path);
        if (!(parts.size() == 3 && parts[0] == "nodes"))
            return -ENOENT;
    }

    size_t len = content.size();
    if (offset >= (off_t)len)
        return 0;

    if (offset + size > len)
        size = len - offset;

    memcpy(buf, content.data() + offset, size);
    return (int)size;
}

static int vsgfs_write(const char *cpath, const char *buf, size_t size,
                       off_t offset, struct fuse_file_info *fi) {
    (void) fi;
    std::string path(cpath);

    // For simplicity: only allow writes from offset 0 and treat as replace
    if (offset != 0) {
        // ignore partial appends to keep logic simple
        return -EOPNOTSUPP;
    }

    std::string data(buf, buf + size);
    int rc = setFileContent(path, data);
    if (rc == 0) {
        return (int)size;
    } else {
        return rc;
    }
}

// mkdir /nodes/<id> => create new node
static int vsgfs_mkdir(const char *cpath, mode_t mode) {
    (void)mode;
    std::string path(cpath);
    auto parts = splitPath(path);

    if (parts.size() == 2 && parts[0] == "nodes") {
        const std::string &id = parts[1];

        if (g_nodes.find(id) != g_nodes.end())
            return -EEXIST;

        Node n;
        n.id   = id;
        n.name = id;
        n.type = "group";
        g_nodes[id] = n;
        return 0;
    }

    // Other mkdirs not supported
    return -EACCES;
}

static struct fuse_operations vsgfs_oper = {
    .getattr = vsgfs_getattr,
    .readdir = vsgfs_readdir,
    .open    = vsgfs_open,
    .read    = vsgfs_read,
    .write   = vsgfs_write,
    .mkdir   = vsgfs_mkdir,
};

int main(int argc, char *argv[]) {
    // Seed with a couple of nodes
    g_nodes["root"] = Node{"root", "RootNode", "group"};
    g_nodes["cube"] = Node{"cube", "Cube01",   "mesh"};

    std::cout << "vsgfs: starting with "
              << g_nodes.size() << " nodes\n";

    return fuse_main(argc, argv, &vsgfs_oper, nullptr);
}

