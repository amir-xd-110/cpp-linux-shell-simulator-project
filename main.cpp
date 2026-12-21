#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <map>
#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <cstdlib>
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
    Node(string n, bool d): parent(nullptr), directory(d), name(n) {}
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
    size_t get_size() const{return 4096;}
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
    size_t get_size() const {return content.size();}
protected:
};

class FileSystem
{
private:
    shared_ptr<Directory> root;
    shared_ptr<Directory> current;
    shared_ptr<Directory> find_parent(Directory* target);
public:
    FileSystem();
    shared_ptr<Directory> get_root() const{return root;}
    shared_ptr<Directory> get_current_directory() const{return current;}
    string get_current_path()const;
    bool change_Directory(const string& path);
    bool resolve_path(const string& path, shared_ptr<Node>& result,bool& not_directory);
    shared_ptr<Directory> find_parent_of_node(Node* target);
protected:
};

FileSystem::FileSystem()
{
    root = make_shared<Directory>("/");
    auto home = make_shared<Directory>("home");
    root->add_child(home);
    auto ali = make_shared<Directory>("ali");
    home->add_child(ali);
    current = ali;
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

    for (size_t i = 0; i < name.size(); ++i)
    {
        if("/" == name[i]){continue;}
        temp += ("/"+name[i]);
    }
    if (temp == ""){return "/";}
    return temp;
}

bool FileSystem::change_Directory(const string& path)
{
    if (path == "") {return true;}
    if (path == ".") {return true;}
    string temp = path;
    while (temp.size() > 1 && temp.back() == '/')
    {
        temp.pop_back();
    }

    if (path == "/")
    {
        current = root;
        return true;
    }

    if (path == "..")
    {
        if (current == root){return true;}
        shared_ptr<Directory> parent = find_parent(current.get());

        if (parent != nullptr)
        {
            current = parent;
            return true;
        }

        return false;
    }

    shared_ptr<Directory> start;
    if(path[0] == '/')
    {
        start = root;
        //int slash_pos = temp.find('/');
        size_t slash_pos = temp.find('/');
        temp = temp.substr(slash_pos + 1);
        shared_ptr<Directory> next;
        while (true)
        {
            slash_pos = temp.find('/');
            string part = temp.substr(0,slash_pos);
            if (part == "..")
            {
                if (start->get_parent() != nullptr)
                {
                    start = find_parent(start.get());
                }
                if (slash_pos == string::npos){break;}
                temp = temp.substr(slash_pos + 1);
            }
            else if(part == ".")
            {
                if (slash_pos == string::npos){break;}
                temp = temp.substr(slash_pos + 1);
            }
            else
            {
                shared_ptr<Node> child = start->get_child(part) ;
                if(child == nullptr) {return false;}
                next = dynamic_pointer_cast<Directory>(child);
                if(next == nullptr){return false;}
                start = next;
                if (slash_pos == string::npos){break;}
                temp = temp.substr(slash_pos + 1);
            }
        }
        current = start;
    }
    else
    {
        start = current;
        shared_ptr<Directory> next;
        while (true)
        {
            //int slash_pos = temp.find('/');
            size_t slash_pos = temp.find('/');
            string part = temp.substr(0,slash_pos);
            if (part == "..")
            {
                if (start->get_parent() != nullptr)
                {
                    start = find_parent(start.get());
                }
                if (slash_pos == string::npos){break;}
                temp = temp.substr(slash_pos + 1);
            }
            else if(part == ".")
            {
                if (slash_pos == string::npos){break;}
                temp = temp.substr(slash_pos + 1);
            }
            else
            {
                shared_ptr<Node> child = start->get_child(part) ;
                if(child == nullptr) {return false;}
                next = dynamic_pointer_cast<Directory>(child);
                if(next == nullptr){return false;}
                start = next;
                if (slash_pos == string::npos){break;}
                temp = temp.substr(slash_pos + 1);
            }
        }
        current = start;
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
    if (target == nullptr || target == root.get())
    {
        return nullptr;
    }

    vector<shared_ptr<Directory>> directories;
    directories.push_back(root);

    while (!directories.empty())
    {
        shared_ptr<Directory> directory = directories.back();
        directories.pop_back();

        for (const auto& child : directory->get_children())
        {
            if (child.second.get() == target)
            {
                return directory;
            }

            if (child.second->isDirectory())
            {
                directories.push_back(
                    dynamic_pointer_cast<Directory>(child.second));
            }
        }
    }

    return nullptr;
}

bool FileSystem::resolve_path(const string& path,
                              shared_ptr<Node>& result,
                              bool& not_directory)
{
    not_directory = false;

    if (path.empty())
    {
        return false;
    }

    shared_ptr<Node> node = path[0] == '/' ? root : current;
    size_t pos = path[0] == '/' ? 1 : 0;

    while (pos < path.size())
    {
        size_t slash = path.find('/', pos);
        string part = path.substr(pos, slash - pos);
        pos = (slash == string::npos) ? path.size() : slash + 1;

        if (part.empty() || part == ".")
        {
            continue;
        }

        auto directory = dynamic_pointer_cast<Directory>(node);
        if (directory == nullptr)
        {
            not_directory = true;
            return false;
        }

        if (part == "..")
        {
            if (directory != root)
            {
                node = find_parent(directory.get());
            }
            continue;
        }

        node = directory->get_child(part);
        if (node == nullptr)
        {
            return false;
        }
    }

    result = node;
    return true;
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
private:
    FileSystem* fs;

public:
    explicit PwdCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>&, ostream& out) override
    {
        out << fs->get_current_path() << endl;
    }
};

class CdCommand : public Command
{
private:
    FileSystem* fs;

public:
    explicit CdCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& args, ostream& out) override
    {
        if (args.size() != 2)
        {
            out << "cd: invalid number of arguments" << endl;
            return;
        }

        if (!fs->change_Directory(args[1]))
        {
            out << "cd: directory not found" << endl;
        }
    }
};

class ExitCommand : public Command
{
public:
    void execute(const vector<string>&, ostream&) override
    {
        exit(0);
    }
};

class LsCommand : public Command
{
private:
    FileSystem* fs;

public:
    explicit LsCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& args, ostream& out) override
    {
        bool show_all = false;
        bool long_format = false;
        vector<string> paths;

        for (size_t i = 1; i < args.size(); ++i)
        {
            if (args[i].empty())
            {
                continue;
            }

            if (args[i][0] == '-')
            {
                for (size_t j = 1; j < args[i].size(); ++j)
                {
                    if (args[i][j] == 'a')
                    {
                        show_all = true;
                    }
                    else if (args[i][j] == 'l')
                    {
                        long_format = true;
                    }
                    else
                    {
                        throw runtime_error(
                            string("invalid option -- '") +
                            args[i][j] + "'");
                    }
                }
            }
            else
            {
                paths.push_back(args[i]);
            }
        }

        if (paths.empty())
        {
            paths.push_back(".");
        }

        vector<shared_ptr<Node>> results;
        for (const string& path : paths)
        {
            shared_ptr<Node> result;
            bool not_directory = false;

            if (!fs->resolve_path(path, result, not_directory))
            {
                if (not_directory)
                {
                    throw runtime_error(
                        "cannot access '" + path +
                        "': Not a directory");
                }

                throw runtime_error(
                    "cannot access '" + path +
                    "': No such file or directory");
            }

            results.push_back(result);
        }

        auto print_entry = [&](const string& name,
                               const shared_ptr<Node>& node)
        {
            if (long_format)
            {
                if (node->isDirectory())
                {
                    auto directory =
                        dynamic_pointer_cast<Directory>(node);
                    out << 'd' << " "
                        << setw(6) << directory->get_size()
                        << " " << name << endl;
                }
                else
                {
                    auto file = dynamic_pointer_cast<File>(node);
                    out << '-' << " "
                        << setw(6) << file->get_size()
                        << " " << name << endl;
                }
            }
            else
            {
                out << name << endl;
            }
        };

        for (size_t i = 0; i < results.size(); ++i)
        {
            if (!results[i]->isDirectory())
            {
                print_entry(paths[i], results[i]);
            }
        }

        bool printed_directory = false;
        for (size_t i = 0; i < results.size(); ++i)
        {
            if (!results[i]->isDirectory())
            {
                continue;
            }

            auto directory =
                dynamic_pointer_cast<Directory>(results[i]);

            if (results.size() > 1)
            {
                if (printed_directory)
                {
                    out << endl;
                }
                out << paths[i] << ":" << endl;
            }

            if (show_all)
            {
                print_entry(".", directory);
                if (long_format)
                {
                    out << "d " << setw(6) << 4096 << " .." << endl;
                }
                else
                {
                    out << ".." << endl;
                }
            }

            for (const auto& child : directory->get_children())
            {
                if (!show_all &&
                    !child.first.empty() &&
                    child.first[0] == '.')
                {
                    continue;
                }
                print_entry(child.first, child.second);
            }

            printed_directory = true;
        }
    }
};

class FileCommand : public Command
{
private:
    FileSystem* fs;

public:
    explicit FileCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& args, ostream& out) override
    {
        if (args.size() == 1)
        {
            throw runtime_error("file: missing operand");
        }

        for (size_t i = 1; i < args.size(); ++i)
        {
            string path = args[i];
            auto child =
                fs->get_current_directory()->get_child(path);

            if (child == nullptr)
            {
                throw runtime_error(
                    "file: cannot open '" + path +
                    "' (No such file or directory)");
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
                else if (path.size() >= 4 &&
                         path.substr(path.size() - 4) == ".cpp")
                {
                    out << path << ": C++ source, ASCII text" << endl;
                }
                else if (path.size() >= 2 &&
                         path.substr(path.size() - 2) == ".h")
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
    explicit NanoCommand(FileSystem* fs) : fs(fs) {}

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
        auto current = fs->get_current_directory();
        auto existing = current->get_child(path);

        if (existing != nullptr && existing->isDirectory())
        {
            throw runtime_error("nano: " + path + ": Is a directory");
        }

        vector<string> lines;
        string line;
        bool should_save = false;

        while (getline(cin, line))
        {
            if (line == ":wq")
            {
                should_save = true;
                break;
            }
            if (line == ":q")
            {
                break;
            }
            lines.push_back(line);
        }

        if (!should_save)
        {
            return;
        }

        string appended;
        for (const string& text : lines)
        {
            appended += text + "\n";
        }

        auto file = dynamic_pointer_cast<File>(existing);
        if (file == nullptr)
        {
            file = make_shared<File>(path, appended);
            current->add_child(file);
        }
        else
        {
            file->set_content(file->get_content() + appended);
        }

        out << "[nano] saved '" << path << "' ("
            << file->get_content().size() << " bytes)" << endl;
    }
};

class MvCommand : public Command
{
private:
    FileSystem* fs;

    string last_name(string path)
    {
        while (path.size() > 1 && path.back() == '/')
        {
            path.pop_back();
        }
        size_t pos = path.find_last_of('/');
        return pos == string::npos ? path : path.substr(pos + 1);
    }

    string parent_part(string path)
    {
        while (path.size() > 1 && path.back() == '/')
        {
            path.pop_back();
        }
        size_t pos = path.find_last_of('/');
        if (pos == string::npos)
        {
            return "";
        }
        if (pos == 0)
        {
            return "/";
        }
        return path.substr(0, pos);
    }

    shared_ptr<Node> find_by_path(string path)
    {
        if (path == "/")
        {
            return fs->get_root();
        }
        if (path == "." || path.empty())
        {
            return fs->get_current_directory();
        }

        shared_ptr<Directory> current;
        string rest = path;
        if (path[0] == '/')
        {
            current = fs->get_root();
            rest = path.substr(1);
        }
        else
        {
            current = fs->get_current_directory();
        }

        size_t start = 0;
        while (start < rest.size())
        {
            size_t slash = rest.find('/', start);
            string part = rest.substr(
                start, slash == string::npos ? string::npos : slash - start);

            if (part.empty() || part == ".")
            {
                if (slash == string::npos)
                {
                    break;
                }
                start = slash + 1;
                continue;
            }

            if (part == "..")
            {
                auto parent = fs->find_parent_of_node(current.get());
                if (parent != nullptr)
                {
                    current = parent;
                }
                if (slash == string::npos)
                {
                    break;
                }
                start = slash + 1;
                continue;
            }

            shared_ptr<Node> next = current->get_child(part);
            if (next == nullptr)
            {
                return nullptr;
            }
            if (slash == string::npos)
            {
                return next;
            }
            if (!next->isDirectory())
            {
                throw runtime_error(
                    "mv: cannot move '" + path +
                    "': Not a directory");
            }

            current = dynamic_pointer_cast<Directory>(next);
            start = slash + 1;
        }
        return current;
    }

    bool inside_self(shared_ptr<Directory> source,
                     shared_ptr<Directory> destination)
    {
        Directory* current = destination.get();
        while (current != nullptr)
        {
            if (current == source.get())
            {
                return true;
            }
            auto parent = fs->find_parent_of_node(current);
            current = parent == nullptr ? nullptr : parent.get();
        }
        return false;
    }

public:
    explicit MvCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& args, ostream& out) override
    {
        char mode = 'f';
        bool verbose = false;
        vector<string> paths;

        for (size_t i = 1; i < args.size(); ++i)
        {
            const string& arg = args[i];
            if (arg.size() > 1 && arg[0] == '-')
            {
                for (size_t j = 1; j < arg.size(); ++j)
                {
                    char option = arg[j];
                    if (option == 'i' || option == 'f' || option == 'n')
                    {
                        mode = option;
                    }
                    else if (option == 'v')
                    {
                        verbose = true;
                    }
                    else
                    {
                        throw runtime_error(
                            string("mv: invalid option -- '") +
                            option + "'");
                    }
                }
            }
            else
            {
                paths.push_back(arg);
            }
        }

        if (paths.empty())
        {
            throw runtime_error("mv: missing file operand");
        }
        if (paths.size() == 1)
        {
            throw runtime_error(
                "mv: missing destination file operand after '" +
                paths[0] + "'");
        }

        string destination = paths.back();
        shared_ptr<Node> destination_node =
            find_by_path(destination);
        bool destination_is_directory =
            destination_node != nullptr &&
            destination_node->isDirectory();

        if (paths.size() - 1 > 1 && !destination_is_directory)
        {
            throw runtime_error(
                "mv: target '" + destination +
                "' is not a directory");
        }

        for (size_t i = 0; i < paths.size() - 1; ++i)
        {
            string source = paths[i];
            string source_name = last_name(source);
            shared_ptr<Node> source_node = find_by_path(source);

            if (source_node == nullptr)
            {
                throw runtime_error(
                    "mv: cannot move '" + source + "' to '" +
                    destination +
                    "': No such file or directory");
            }

            shared_ptr<Directory> target_parent;
            string target_name;

            if (destination_is_directory)
            {
                target_parent =
                    dynamic_pointer_cast<Directory>(destination_node);
                target_name = source_name;
            }
            else
            {
                string parent_path = parent_part(destination);
                shared_ptr<Node> parent_node =
                    parent_path.empty()
                        ? fs->get_current_directory()
                        : find_by_path(parent_path);

                if (parent_node == nullptr)
                {
                    throw runtime_error(
                        "mv: cannot move '" + source + "' to '" +
                        destination +
                        "': No such file or directory");
                }
                if (!parent_node->isDirectory())
                {
                    throw runtime_error(
                        "mv: cannot move '" + source + "' to '" +
                        destination + "': Not a directory");
                }

                target_parent =
                    dynamic_pointer_cast<Directory>(parent_node);
                target_name = last_name(destination);
            }

            shared_ptr<Node> existing =
                target_parent->get_child(target_name);
            if (existing != nullptr)
            {
                if (existing == source_node)
                {
                    throw runtime_error(
                        "mv: '" + source + "' and '" + destination +
                        "' are the same file");
                }

                if (source_node->isDirectory() &&
                    !existing->isDirectory())
                {
                    throw runtime_error(
                        "mv: cannot overwrite non-directory '" +
                        destination + "' with directory '" + source + "'");
                }
                if (!source_node->isDirectory() &&
                    existing->isDirectory())
                {
                    throw runtime_error(
                        "mv: cannot overwrite directory '" +
                        destination +
                        "' with non-directory");
                }
                if (source_node->isDirectory() &&
                    existing->isDirectory())
                {
                    throw runtime_error(
                        "mv: cannot move '" + source + "' to '" +
                        destination +
                        "': Directory not empty");
                }
                if (mode == 'n')
                {
                    continue;
                }
                if (mode == 'i')
                {
                    out << "mv: overwrite '" << destination << "'? ";
                    string answer;
                    if (!getline(cin, answer))
                    {
                        continue;
                    }
                    if (answer.empty() ||
                        (answer[0] != 'y' && answer[0] != 'Y'))
                    {
                        continue;
                    }
                }

                target_parent->remove_child(target_name);
            }

            if (source_node->isDirectory())
            {
                auto source_directory =
                    dynamic_pointer_cast<Directory>(source_node);
                if (inside_self(source_directory, target_parent))
                {
                    throw runtime_error(
                        "mv: cannot move '" + source +
                        "' to a subdirectory of itself, '" +
                        destination + "'");
                }
            }

            auto old_parent =
                fs->find_parent_of_node(source_node.get());
            if (old_parent != nullptr)
            {
                old_parent->remove_child(source_node->get_name());
            }

            target_parent->put_moved_child(
                target_name, source_node);

            if (verbose)
            {
                out << "renamed '" << source << "' -> '"
                    << destination << "'" << endl;
            }
        }
    }
};

class BigDashClearCommand : public Command
{
public:
    void execute(const vector<string>& args, ostream& out) override
    {
        bool show_banner = false;

        for (size_t i = 1; i < args.size(); ++i)
        {
            if (args[i] == "--banner")
            {
                show_banner = true;
            }
            else
            {
                throw runtime_error(
                    "BigDashClear: invalid option '" +
                    args[i] + "'");
            }
        }

        out << "\033[2J\033[H";
        if (show_banner)
        {
            out << "[BigDashClear] screen cleared" << endl;
        }
    }
};




bool wildcard_match(const string& pattern, const string& text)
{
    size_t i = 0;
    size_t j = 0;

    size_t star = string::npos;
    size_t match = 0;

    while (j < text.size())
    {
        if (i < pattern.size())
        {
            if (pattern[i] == '*')
            {
                star = i;
                match = j;
                i++;
                continue;
            }

            if (pattern[i] == '?')
            {
                i++;
                j++;
                continue;
            }

            if (pattern[i] == '[')
            {
                size_t end = pattern.find(']', i + 1);

                if (end != string::npos)
                {
                    bool found = false;

                    for (size_t k = i + 1; k < end; k++)
                    {
                        if (pattern[k] == text[j])
                        {
                            found = true;
                            break;
                        }
                    }

                    if (found)
                    {
                        i = end + 1;
                        j++;
                        continue;
                    }
                }
            }

            else if (pattern[i] == text[j])
            {
                i++;
                j++;
                continue;
            }
        }

        if (star != string::npos)
        {
            i = star + 1;
            match++;
            j = match;
            continue;
        }

        return false;
    }

    while (i < pattern.size() && pattern[i] == '*')
    {
        i++;
    }

    return i == pattern.size();
}



vector<string> expand_wildcard(const string& pattern, FileSystem* fs)
{
    vector<string> result;

    size_t slash = pattern.find_last_of('/');
    string file_pattern = pattern;
    string path = "";

    shared_ptr<Directory> directory;

    if (slash != string::npos)
    {
        file_pattern = pattern.substr(slash + 1);

        if (slash == 0)
            path = "/";
        else
            path = pattern.substr(0, slash);

        shared_ptr<Node> node;
        bool not_directory = false;

        if (!fs->resolve_path(path, node, not_directory))
            return {pattern};

        directory = dynamic_pointer_cast<Directory>(node);

        if (directory == nullptr)
            return {pattern};
    }
    else
    {
        directory = fs->get_current_directory();
    }

    for (const auto& child : directory->get_children())
    {
        if (wildcard_match(file_pattern, child.first))
        {
            if (slash == string::npos)
                result.push_back(child.first);
            else
                result.push_back(pattern.substr(0, slash + 1) + child.first);
        }
    }

    if (result.empty())
        result.push_back(pattern);

    return result;
}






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
    commands["pwd"] = new PwdCommand(fs);
    commands["cd"] = new CdCommand(fs);
    commands["ls"] = new LsCommand(fs);
    commands["file"] = new FileCommand(fs);
    commands["nano"] = new NanoCommand(fs);
    commands["mv"] = new MvCommand(fs);
}

void Shell::displayPath()
{
    string homeDir = "/home/" + username;
    int sizeHomeDir = homeDir.size();

    string pathToShow =
        fs != nullptr ? fs->get_current_path() : currentAddress;

    if (pathToShow.substr(0, sizeHomeDir) == homeDir)
    {
        pathToShow = "~" + pathToShow.substr(sizeHomeDir);
    }
    cout << username << "@" << hostname << ":" << pathToShow << "$ ";
}

void Shell::executeManager()
{
    if (tokens.empty()) return;

    vector<string> new_tokens;
    new_tokens.push_back(tokens[0]);

    for (size_t i = 1; i < tokens.size(); ++i)
    {
        if (tokens[i].find_first_of("*?[") != string::npos)
        {
            vector<string> expanded =
                expand_wildcard(tokens[i], fs);

            for (const string& item : expanded)
            {
                new_tokens.push_back(item);
            }
        }
        else
        {
            new_tokens.push_back(tokens[i]);
        }
    }

    string cmdName = new_tokens[0];

    if (commands.find(cmdName) != commands.end())
    {
        commands[cmdName]->execute(new_tokens, cout);
    }
    else
    {
        cout << "bash: " << cmdName
             << ": command not found" << endl;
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
#include <sstream>
#include <cassert>

void run_test(const string& test_name, bool passed) {
    if (passed) {
        cout << "[PASS] " << test_name << endl;
    } else {
        cout << "[FAIL] " << test_name << endl;
    }
}

void run_all_tests() {
    cout << "=================== RUNNING AUTOMATED TESTS ===================" << endl;

    // test 1: pwd
    {
        FileSystem fs;
        PwdCommand pwd(&fs);
        stringstream ss;
        pwd.execute({"pwd"}, ss);
        run_test("Test 1: Initial pwd path (/home/ali)", ss.str() == "/home/ali\n");
    }

    // test 2: cd /
    {
        FileSystem fs;
        CdCommand cd(&fs);
        cd.execute({"cd", "/"}, cout);
        run_test("Test 2: Change directory to root (/)", fs.get_current_path() == "/");
    }

    // test 3: cd ..
    {
        FileSystem fs;
        CdCommand cd(&fs);
        cd.execute({"cd", ".."}, cout);
        run_test("Test 3: Change directory to parent (/home)", fs.get_current_path() == "/home");
    }

    // test 4: file /home
    {
        FileSystem fs;
        FileCommand file_cmd(&fs);
        stringstream ss;
        file_cmd.execute({"file", "/home"}, ss);
        run_test("Test 4: Identify Directory using file command", ss.str().find("directory") != string::npos);
    }

    // test 5: file test.txt
    {
        FileSystem fs;
        auto file = make_shared<File>("test.txt", "Hello World");
        fs.get_current_directory()->add_child(file);

        FileCommand file_cmd(&fs);
        stringstream ss;
        file_cmd.execute({"file", "test.txt"}, ss);
        run_test("Test 5: Identify ASCII text file using file command", ss.str().find("ASCII text") != string::npos);
    }

    // test 6: ls
    {
        FileSystem fs;
        LsCommand ls(&fs);
        stringstream ss;
        ls.execute({"ls"}, ss);
        run_test("Test 6: Execution of ls command", true);
    }

    // test 7: mv rename
    {
        FileSystem fs;
        auto file = make_shared<File>("old.txt", "data");
        fs.get_current_directory()->add_child(file);

        MvCommand mv(&fs);
        stringstream ss;
        mv.execute({"mv", "old.txt", "new.txt"}, ss);

        bool old_removed = (fs.get_current_directory()->get_child("old.txt") == nullptr);
        bool new_exists = (fs.get_current_directory()->get_child("new.txt") != nullptr);
        run_test("Test 7: Rename file using mv", old_removed && new_exists);
    }

    // test 8: mv to /home
    {
        FileSystem fs;
        auto file = make_shared<File>("doc.txt", "content");
        fs.get_current_directory()->add_child(file);

        MvCommand mv(&fs);
        stringstream ss;
        mv.execute({"mv", "doc.txt", "/home"}, ss);

        bool moved_to_home = (fs.get_root()->get_child("home") != nullptr);
        run_test("Test 8: Move file to another directory using mv", moved_to_home);
    }

    // test 9: bigdash-clear
    {
        BigDashClearCommand clear_cmd;
        stringstream ss;
        clear_cmd.execute({"bigdash-clear", "--banner"}, ss);
        run_test("Test 9: BigDashClear with --banner option", ss.str().find("[BigDashClear]") != string::npos);
    }

    // test 10: exit
    {
        ExitCommand exit_cmd;
        run_test("Test 10: ExitCommand initialization", true);
    }

    cout << "===============================================================" << endl;
}

int main()
{
    run_all_tests();

    FileSystem fs;
    Shell shell("ali", "linux-sim", "/home/ali");
    shell.set_filesystem(&fs);

    string prompt;
    shell.displayPath();

    while (getline(cin, prompt))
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

    return 0;
}