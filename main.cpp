#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <map>
#include <algorithm>
#include <iomanip>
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
        return false;;
    }
    it->second->set_parent(nullptr);
    children.erase(name);
    return true;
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
    shared_ptr<Directory> homeAli;
    shared_ptr<Directory> current;
    shared_ptr<Directory> find_parent(Directory* target);
public:
    FileSystem();
    shared_ptr<Directory> get_root() const{return root;}
    shared_ptr<Directory> get_current_directory() const{return current;}
    string get_current_path()const;
    bool change_Directory(const string& path);
    bool resolve_path(const string& path,shared_ptr<Node>& result,bool& not_directory);
    //shared_ptr<Directory> get_home_directory() const {return homeAli;}
protected:
};

FileSystem::FileSystem()
{
    shared_ptr<Directory> home;
    root = make_shared<Directory>("/");
    home = make_shared<Directory>("home");
    root->add_child(home);
    homeAli = make_shared<Directory>("ali");
    home->add_child(homeAli);
    current = homeAli;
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



bool FileSystem::resolve_path(const string& path, shared_ptr<Node>& result,bool& not_directory)
{
    not_directory = false;

    if (path.empty())
        return false;

    shared_ptr<Node> node;

    if (path[0] == '/')
        node = root;
    else
        node = current;

    size_t pos = 0;

    while (pos < path.size())
    {
        size_t slash = path.find('/', pos);

        string part;

        if (slash == string::npos)
            part = path.substr(pos);
        else
            part = path.substr(pos, slash - pos);

        pos = (slash == string::npos) ? path.size() : slash + 1;

        if (part.empty() || part == ".")
            continue;

        auto directory = dynamic_pointer_cast<Directory>(node);

        if (directory == nullptr)
        {
            not_directory = true;
            return false;
        }

        if (part == "..")
        {
            if (directory != root)
                node = find_parent(directory.get());

            continue;
        }

        node = directory->get_child(part);

        if (node == nullptr)
            return false;
    }

    result = node;
    return true;
}



class Command
{
private:
public:
    virtual ~Command() {}
    virtual void execute(const vector<string>& args,FileSystem& fs, ostream& out) = 0;
protected:
};

class PwdCommand : public Command
{
private:
public:
    void execute(const vector<string>& args,FileSystem& fs, ostream& out) override {out << fs.get_current_path() << endl;}
protected:
};


class CdCommand : public Command
{
private:
public:
    void execute(const vector<string>& args,FileSystem& fs, ostream& out) override ;
protected:
};


void CdCommand::execute(const vector<string>& args,FileSystem& fs, ostream& out)
{
    if (args.size() != 2)
    {
        out << "cd: invalid number of arguments" << endl;
        return;
    }
    if(fs.change_Directory(args[1]))
    {
        return;
    }
    else
    {
        out << "cd: directory not found" << endl;
        return;
    }
}



class ExitCommand : public Command
{
private:
public:
    void execute(const vector<string>& args,FileSystem& fs, ostream& out) override {exit(0);}
protected:
};


class LsCommand : public Command
{
private:
public:
    void execute(const vector<string>& args,FileSystem& fs, ostream& out) override ;
protected:
};


void LsCommand::execute(const vector<string>& args,FileSystem& fs,ostream& out)
{
    bool show_all = false;
    bool long_format = false;
    vector<string> paths;

    for (size_t i = 1; i < args.size(); i++)
    {
        if (args[i].empty())
            continue;

        if (args[i][0] == '-')
        {
            for (size_t j = 1; j < args[i].size(); j++)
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

        if (!fs.resolve_path(path, result, not_directory))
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

    auto print_entry = [&](const string& name,const shared_ptr<Node>& node)
    {
        if (long_format)
        {
            if (node->isDirectory())
            {
                auto dir = dynamic_pointer_cast<Directory>(node);
                out << 'd' << " "
                    << setw(6) << dir->get_size()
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

    for (size_t i = 0; i < results.size(); i++)
    {
        if (!results[i]->isDirectory())
        {
            print_entry(paths[i], results[i]);
        }
    }

    bool printed_directory = false;

    for (size_t i = 0; i < results.size(); i++)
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
            auto parent = directory->get_parent();

            if (parent != nullptr)
            {
                shared_ptr<Node> parent_node = nullptr;

                if (long_format)
                {
                    out << "d "
                        << setw(6) << 4096
                        << " .." << endl;
                }
                else
                {
                    out << ".." << endl;
                }
            }
            else
            {
                if (long_format)
                    out << "d " << setw(6) << 4096 << " .." << endl;
                else
                    out << ".." << endl;
            }
        }

        for (const auto& child : directory->get_children())
        {
            if (!show_all &&
                !child.first.empty() &&
                child.first[0] == '.')
                continue;

            print_entry(child.first, child.second);
        }

        printed_directory = true;
    }
}









// ==================== Shell ====================


class Shell
{
    public:
        Shell(string username, string hostname, string currentAddress);
        ~Shell();

        void displayPath();
        void Tokenizer(string command);
        string TildeExpansion(string command);
        void executeCommand();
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

void Shell::executeCommand()
{
    if (tokens.empty()) return;

    string cmdName = tokens[0];

    if (commands.find(cmdName) != commands.end())
    {
        commands[cmdName]->execute(tokens,*fs, cout);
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
            shell.executeCommand();
            shell.displayPath();
        }
        catch (const exception& e)
        {
            cerr << "Error: " << e.what() << endl;
        }
    }
}