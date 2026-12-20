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
protected:
};

class FileSystem
{
private:
    shared_ptr<Directory> root;
    shared_ptr<Directory> home;
    shared_ptr<Directory> current;
public:
    FileSystem();
    shared_ptr<Directory> get_root() const{return root;}
    shared_ptr<Directory> get_current_directory() const{return current;}
    string get_current_path()const;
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
class CdCommand : public Command {
private:
    FileSystem* fs;
public:
    CdCommand(FileSystem* fs) : fs(fs) {}

    void execute(const vector<string>& tokens, ostream& out) override {
        if (tokens.size() == 1) {
            // رفتن به پوشه خانه (/home/ali)
            //fs->change_directory("/home/ali");
        } 
        else if (tokens.size() == 2) {
            // رفتن به آدرس داده‌شده
            //fs->change_directory(tokens[1]);
        } 
        else {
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