#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <map>
#include <algorithm>
using namespace std;

// ==================== FileSystem ====================
class Directory;
class Node
{
private:
    Directory* parent;
    bool directory;
    string name;

public:
    virtual ~Node() = default;
    bool isDirectory() const {return directory;}
    void set_parent(Directory* d) {parent = d;}
    Directory* get_parent() const {return parent;}
    string get_name() const {return name;}
    void set_name(string n) {name = n;}
    virtual string get_type() const = 0;

protected:
    Node(string n , bool d): parent(nullptr) ,name(n), directory(d) {}
};

class Directory : public Node
{
private:
    map<string, shared_ptr<Node>> children;

public:
    Directory(string n) : Node(n,true){}
    string get_type() const override {return "Directory";}
    shared_ptr<Node> get_child (const string& name) const;
    bool add_child( shared_ptr<Node> node);
    bool remove_child(const string& name);
    void put_moved_child(string new_name, shared_ptr<Node> node);
    const map<string, shared_ptr<Node>>& get_children() const {return this->children;}
protected:
};

shared_ptr<Node> Directory::get_child (const string& name) const
{
    auto it = children.find(name);
    if (it != children.end())
    {
        return it->second;
    }
    else
    {
        return nullptr;
    }
}

bool Directory::add_child(shared_ptr<Node> node)
{
    if(node == nullptr)
    {
        return false;
    }
    if (this == node.get())
    {
        return false;
    }
    Directory* ancestor = this;

    while (ancestor != nullptr)
    {
        if (ancestor == node.get())
        {
            return false;
        }

        ancestor = ancestor->get_parent();
    }
    auto it = children.find(node->get_name());
    if (it == children.end())
    {
        if(node->get_parent()== nullptr)
        {
            children.emplace(node->get_name(), node);
            node->set_parent(this);
            return true;
        }
    }
    return false;
}

bool Directory::remove_child(const string& name)
{
    auto it = children.find(name);
    if (it == children.end())
    {
        return false;
    }
    it->second->set_parent(nullptr);
    children.erase(name);
    return true;
}

void Directory::put_moved_child(string new_name, shared_ptr<Node> node)
{
    node->set_name(new_name);
    node->set_parent(this);
    children[new_name] = node;
}

class File : public Node
{
private:
    string content;
public:
    File(string n,string text) : Node(n,false), content(text){}
    string get_type() const override {return "File";}
    string get_content() const{return content;}
    void set_content(const string& s) {content = s;}
protected:
};

class FileSystem
{
private:
    shared_ptr<Directory> root;
    shared_ptr<Directory> home;
    shared_ptr<Directory> current;
    shared_ptr<Directory> find_parent(Directory* target);
public:
    FileSystem();
    shared_ptr<Directory> get_root() const{return root;}
    shared_ptr<Directory> get_current_directory() const{return current;}
    string get_current_path()const;
    bool change_Directory(const string& path);
    shared_ptr<Directory> find_parent_of_node(Node* target);
protected:
};

FileSystem::FileSystem()
{
    shared_ptr<Directory> home;
    root = make_shared<Directory>("/");
    home = make_shared<Directory>("home");
    root->add_child(home);
    home = make_shared<Directory>("Ali");
    home->add_child(home);
    current = home;
}

string FileSystem::get_current_path() const
{
    vector<string>name;
    Directory* directory = current.get();
    while(directory != nullptr)
    {
        name.push_back(directory->get_name());
        directory = directory->get_parent();
    }
    reverse(name.begin(), name.end());
    string temp;

    for (int i = 0 ; i < name.size() ; i++)
    {
        if("/" == name[i]){continue;}
        temp += ("/"+name[i]);
    }
    if (temp == ""){return "/";}
    return temp;
}

bool FileSystem::change_Directory(const string& path)
{
    if (path == "") {return false;}
    if (path == ".") {return true;}

    if (path == "/")
    {
        current = root;
        return true;
    }

    if (path == "..")
    {
        if (current == root){return true;}
        current = find_parent(current.get());
        return true;
    }

    Directory* start;
    string temp = path;
    if(path[0] == '/')
    {
        start = root.get();
        int slash_pos = temp.find('/');
        temp = temp.substr(slash_pos + 1);
        shared_ptr<Directory> next;
        while (true)
        {
            slash_pos = temp.find('/');
            string part = temp.substr(0,slash_pos);
            temp = temp.substr(slash_pos + 1);
            shared_ptr<Node> child = start->get_child(part);
            if(child == nullptr) {return false;}
            next = dynamic_pointer_cast<Directory>(child);
            if(next == nullptr){return false;}
            start = next.get();
            if (slash_pos == string::npos){break;}
        }
        current = next;
    }
    else
    {
        start = current.get();
        shared_ptr<Node> child = start->get_child(path);
        if(child == nullptr) {return false;}
        shared_ptr<Directory> next;
        next = dynamic_pointer_cast<Directory>(child);
        if(next == nullptr){return false;}
        current = next;
    }
    return true;
}

shared_ptr<Directory> FileSystem::find_parent(Directory* target)
{
    vector<shared_ptr<Directory>> directories;
    directories.push_back(root);

    while (!directories.empty())
    {
        shared_ptr<Directory> directory = directories.back();
        directories.pop_back();

        for (auto it = directory->get_children().begin();
             it != directory->get_children().end(); it++)
        {
            shared_ptr<Node> child = it->second;

            if (child.get() == target)
            {
                return directory;
            }

            if (child->isDirectory())
            {
                shared_ptr<Directory> next =
                    dynamic_pointer_cast<Directory>(child);

                directories.push_back(next);
            }
        }
    }

    return nullptr;
}

shared_ptr<Directory> FileSystem::find_parent_of_node(Node* target)
{
    if (target == nullptr || target == root.get()) return nullptr;

    vector<shared_ptr<Directory>> dirs;
    dirs.push_back(root);

    while (!dirs.empty())
    {
        shared_ptr<Directory> dir = dirs.back();
        dirs.pop_back();

        for (auto it = dir->get_children().begin();
             it != dir->get_children().end(); it++)
        {
            shared_ptr<Node> child = it->second;
            if (child.get() == target)
            {
                return dir;
            }
            if (child->isDirectory())
            {
                shared_ptr<Directory> next = dynamic_pointer_cast<Directory>(child);
                dirs.push_back(next);
            }
        }
    }
    return nullptr;
}

// ==================== Shell ====================
class Command
{
    public:
        virtual ~Command() {}
        virtual void execute(const vector<string>& args, ostream& out) = 0;
};

class PwdCommand : public Command
{
    public:
        void execute(const vector<string>& args, ostream& out) override
        {
            out << "Executing pwd command" << endl;
        }
};

class CdCommand : public Command
{
private:
    FileSystem* fs;
public:
    CdCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& tokens, ostream& out) override
    {
        if (tokens.size() == 1)
        {
            // رفتن به پوشه خانه (/home/ali)
            //fs->change_directory("/home/ali");
        }
        else if (tokens.size() == 2)
        {
            // رفتن به آدرس داده‌شده
            //fs->change_directory(tokens[1]);
        }
        else
        {
            throw runtime_error("cd: too many arguments");
        }
    }
};

class ExitCommand : public Command
{
    public:
        void execute(const vector<string>& args, ostream& out) override
        {
            exit(0);
        }
};

class FileCommand : public Command
{
private:
    FileSystem* fs;

public:
    FileCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& args, ostream& out) override
    {
        if (args.size() == 1)
        {
            throw runtime_error("file: missing operand");
        }

        for (size_t i = 1; i < args.size(); ++i)
        {
            string path = args[i];
            auto currentDir = fs->get_current_directory();
            auto child = currentDir->get_child(path);

            if (child == nullptr)
            {
                throw runtime_error("file: cannot open '" + path + "' (No such file or directory)");
            }

            if (child->isDirectory())
            {
                out << path << ": directory" << endl;
            }
            else
            {
                auto file = dynamic_pointer_cast<File>(child);
                string content = file->get_content();

                if (content.empty())
                {
                    out << path << ": empty" << endl;
                }
                else if (path.size() >= 4 && path.substr(path.size() - 4) == ".cpp")
                {
                    out << path << ": C++ source, ASCII text" << endl;
                }
                else if (path.size() >= 2 && path.substr(path.size() - 2) == ".h")
                {
                    out << path << ": C++ source, ASCII text" << endl;
                }
                else
                {
                    out << path << ": ASCII text" << endl;
                }
            }
        }
    }
};

class NanoCommand : public Command
{
private:
    FileSystem* fs;

public:
    NanoCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& args, ostream& out) override
    {
        if (args.size() < 2)
        {
            throw runtime_error("nano: missing file operand");
        }
        if (args.size() > 2)
        {
            throw runtime_error("nano: too many arguments");
        }

        string path = args[1];
        auto currentDir = fs->get_current_directory();
        auto existing = currentDir->get_child(path);

        if (existing != nullptr && existing->isDirectory())
        {
            throw runtime_error("nano: " + path + ": Is a directory");
        }

        vector<string> lines;
        string line;
        bool shouldSave = false;

        while (getline(cin, line))
        {
            if (line == ":wq")
            {
                shouldSave = true;
                break;
            }
            if (line == ":q")
            {
                shouldSave = false;
                break;
            }
            lines.push_back(line);
        }

        if (!shouldSave)
        {
            return;
        }

        string appended;
        for (const string& l : lines)
        {
            appended += l + "\n";
        }

        shared_ptr<File> file = dynamic_pointer_cast<File>(existing);
        if (file == nullptr)
        {
            file = make_shared<File>(path, appended);
            currentDir->add_child(file);
        }
        else
        {
            file->set_content(file->get_content() + appended);
        }

        out << "[nano] saved '" << path << "' (" << file->get_content().size() << " bytes)" << endl;
    }
};

class MvCommand : public Command
{
private:
    FileSystem* fs;

    string last_name(string path)
    {
        while (path.size() > 1 && path[path.size() - 1] == '/')
        {
            path.erase(path.size() - 1);
        }
        int pos = path.find_last_of('/');
        if (pos == string::npos) return path;
        return path.substr(pos + 1);
    }

    string parent_part(string path)
    {
        while (path.size() > 1 && path[path.size() - 1] == '/')
        {
            path.erase(path.size() - 1);
        }
        int pos = path.find_last_of('/');
        if (pos == string::npos) return "";
        if (pos == 0) return "/";
        return path.substr(0, pos);
    }

    shared_ptr<Node> find_by_path(string path)
    {
        if (path == "/") return fs->get_root();
        if (path == "." || path == "") return fs->get_current_directory();

        shared_ptr<Directory> cur;
        string rest = path;
        if (path[0] == '/')
        {
            cur = fs->get_root();
            rest = path.substr(1);
        }
        else
        {
            cur = fs->get_current_directory();
        }

        int start = 0;
        while (start < (int)rest.size())
        {
            int slash = rest.find('/', start);
            string part;
            if (slash == string::npos)
                part = rest.substr(start);
            else
                part = rest.substr(start, slash - start);

            if (part == "" || part == ".")
            {
                if (slash == string::npos) break;
                start = slash + 1;
                continue;
            }

            if (part == "..")
            {
                shared_ptr<Directory> p = fs->find_parent_of_node(cur.get());
                if (p != nullptr) cur = p;
                if (slash == string::npos) break;
                start = slash + 1;
                continue;
            }

            shared_ptr<Node> next = cur->get_child(part);
            if (next == nullptr) return nullptr;
            if (slash == string::npos) return next;
            if (!next->isDirectory())
                throw runtime_error("mv: cannot move '" + path + "': Not a directory");

            cur = dynamic_pointer_cast<Directory>(next);
            start = slash + 1;
        }
        return cur;
    }

    bool inside_self(shared_ptr<Directory> src_dir, shared_ptr<Directory> dst_parent)
    {
        Directory* walk = dst_parent.get();
        while (walk != nullptr)
        {
            if (walk == src_dir.get()) return true;
            shared_ptr<Directory> p = fs->find_parent_of_node(walk);
            walk = (p != nullptr) ? p.get() : nullptr;
        }
        return false;
    }

public:
    MvCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& args, ostream& out) override
    {
        char mode = 'f';
        bool verbose = false;
        vector<string> paths;

        for (int i = 1; i < (int)args.size(); i++)
        {
            string arg = args[i];
            if (arg.size() > 1 && arg[0] == '-')
            {
                for (int j = 1; j < (int)arg.size(); j++)
                {
                    char c = arg[j];
                    if (c == 'i' || c == 'f' || c == 'n')
                        mode = c;
                    else if (c == 'v')
                        verbose = true;
                    else
                        throw runtime_error(string("mv: invalid option -- '") + c + "'");
                }
            }
            else
            {
                paths.push_back(arg);
            }
        }

        if (paths.size() == 0)
            throw runtime_error("mv: missing file operand");
        if (paths.size() == 1)
            throw runtime_error("mv: missing destination file operand after '" + paths[0] + "'");

        string dst = paths[paths.size() - 1];
        shared_ptr<Node> dst_node = find_by_path(dst);
        bool dst_is_dir = (dst_node != nullptr && dst_node->isDirectory());

        if ((int)paths.size() - 1 > 1 && !dst_is_dir)
            throw runtime_error("mv: target '" + dst + "' is not a directory");

        for (int i = 0; i < (int)paths.size() - 1; i++)
        {
            string src = paths[i];
            string src_name = last_name(src);

            shared_ptr<Node> src_node = find_by_path(src);
            if (src_node == nullptr)
                throw runtime_error("mv: cannot move '" + src + "' to '" + dst + "': No such file or directory");

            shared_ptr<Directory> target_parent;
            string target_name;

            if (dst_is_dir)
            {
                target_parent = dynamic_pointer_cast<Directory>(dst_node);
                target_name = src_name;
            }
            else
            {
                string p_path = parent_part(dst);
                shared_ptr<Node> p_node = (p_path == "") ? fs->get_current_directory() : find_by_path(p_path);
                if (p_node == nullptr)
                    throw runtime_error("mv: cannot move '" + src + "' to '" + dst + "': No such file or directory");
                if (!p_node->isDirectory())
                    throw runtime_error("mv: cannot move '" + src + "' to '" + dst + "': Not a directory");

                target_parent = dynamic_pointer_cast<Directory>(p_node);
                target_name = last_name(dst);
            }

            shared_ptr<Node> existing = target_parent->get_child(target_name);
            if (existing != nullptr)
            {
                if (existing == src_node)
                    throw runtime_error("mv: '" + src + "' and '" + dst + "' are the same file");

                if (src_node->isDirectory() && !existing->isDirectory())
                    throw runtime_error("mv: cannot overwrite non-directory '" + dst + "' with directory '" + src + "'");

                if (!src_node->isDirectory() && existing->isDirectory())
                    throw runtime_error("mv: cannot overwrite directory '" + dst + "' with non-directory");

                if (src_node->isDirectory() && existing->isDirectory())
                    throw runtime_error("mv: cannot move '" + src + "' to '" + dst + "': Directory not empty");

                if (mode == 'n')
                    continue;

                if (mode == 'i')
                {
                    out << "mv: overwrite '" << dst << "'? ";
                    string ans;
                    if (!getline(cin, ans)) continue;
                    if (ans.empty() || (ans[0] != 'y' && ans[0] != 'Y')) continue;
                }

                target_parent->remove_child(target_name);
            }

            if (src_node->isDirectory())
            {
                shared_ptr<Directory> src_dir = dynamic_pointer_cast<Directory>(src_node);
                if (inside_self(src_dir, target_parent))
                    throw runtime_error("mv: cannot move '" + src + "' to a subdirectory of itself, '" + dst + "'");
            }

            shared_ptr<Directory> old_parent = fs->find_parent_of_node(src_node.get());
            if (old_parent != nullptr)
            {
                old_parent->remove_child(src_node->get_name());
            }

            target_parent->put_moved_child(target_name, src_node);

            if (verbose)
                out << "renamed '" << src << "' -> '" << dst << "'" << endl;
        }
    }
};

class BigDashClearCommand : public Command
{
public:
    void execute(const vector<string>& args, ostream& out) override
    {
        bool showBanner = false;

        for (int i = 1; i < (int)args.size(); i++)
        {
            if (args[i] == "--banner")
            {
                showBanner = true;
            }
            else
            {
                throw runtime_error("BigDashClear: invalid option '" + args[i] + "'");
            }
        }

        // پاک کردن صفحه در ترمینال‌های ANSI و بازگشت مکان‌نما به بالا
        out << "\033[2J\033[H";

        if (showBanner)
        {
            out << "[BigDashClear] screen cleared" << endl;
        }
    }
};


class Shell
{
    public:
        Shell(string username, string hostname, string currentAddress);
        ~Shell();

        void displayPath();
        void Tokenizer(string command);
        string TildeExpansion(string command);
        void executeManager();
        void set_filesystem(FileSystem* filesystem);
    private:
        string username;
        string hostname;
        string currentAddress;
        vector<string> tokens;
        map<string, Command*> commands;
        FileSystem* fs;
};

Shell::Shell(string username, string hostname, string currentAddress)
{
    this->username = username;
    this->hostname = hostname;
    this->currentAddress = currentAddress;
    this->fs = nullptr;

    commands["pwd"] = new PwdCommand();
    commands["exit"] = new ExitCommand();
    commands["bigdash-clear"] = new BigDashClearCommand();
}

Shell::~Shell()
{
    for (auto& pair : commands)
    {
        delete pair.second;
    }
}

void Shell::set_filesystem(FileSystem* filesystem)
{
    fs = filesystem;
    commands["file"] = new FileCommand(fs);
    commands["nano"] = new NanoCommand(fs);
    commands["mv"] = new MvCommand(fs);
}

void Shell::displayPath()
{
    string homeDir = "/home/" + username;
    int sizeHomeDir = homeDir.size();

    string pathToShow = currentAddress;

    if (pathToShow.substr(0, sizeHomeDir) == homeDir)
    {
        pathToShow = "~" + pathToShow.substr(sizeHomeDir);
    }
    cout << username << "@" << hostname << ":" << pathToShow << "$ ";
}

void Shell::executeManager()
{
    if (tokens.empty()) return;

    string cmdName = tokens[0];

    if (commands.find(cmdName) != commands.end())
    {
        commands[cmdName]->execute(tokens, cout);
    }
    else
    {
        cout << "bash: " << cmdName << ": command not found" << endl;
    }
}

string Shell::TildeExpansion(string token)
{
    if (!token.empty() && token[0] == '~')
    {
        token = "/home/"+ username + token.substr(1);
    }
    return token;
}

void Shell::Tokenizer(string command)
{
    tokens.clear();
    string token;
    for (char c : command)
    {
        if (c == ' ')
        {
            if (!token.empty())
            {
                tokens.push_back(TildeExpansion(token));
                token.clear();
            }
        }
        else if (c == '\t')
        {
            if (!token.empty())
            {
                tokens.push_back(TildeExpansion(token));
                token.clear();
            }
        }
        else
        {
            token += c;
        }
    }
    if (!token.empty())
    {
        tokens.push_back(TildeExpansion(token));
    }
}

// ==================== main ====================
int main()
{
    FileSystem fs;
    Shell shell("ali", "linux-sim", "/home/ali");
    shell.set_filesystem(&fs);
    string prompt;
    shell.displayPath();
    while (getline(cin,prompt))
    {
        try
        {
            shell.Tokenizer(prompt);
            shell.executeManager();
            shell.displayPath();
        }
        catch (const exception& e)
        {
            cerr << "Error: " << e.what() << endl;
        }
    }
}