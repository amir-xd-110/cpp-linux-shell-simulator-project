#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include<map>
using namespace std;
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




//Directory=========================================================================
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


//File ====================================================================================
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


//FileSystem ================================================
class FileSystem 
{
private:
    shared_ptr<Directory> root;
    shared_ptr<Directory> homeAli;
    shared_ptr<Directory> current;
public:
    FileSystem();
    shared_ptr<Directory> get_root() const{return root;}
    shared_ptr<Directory> get_current_directory() const{return current;}
protected:
};


FileSystem::FileSystem()
{
    shared_ptr<Directory> home;
    root = make_shared<Directory>("/");
    home = make_shared<Directory>("home");
    root->add_child(home);
    homeAli = make_shared<Directory>("Ali");
    home->add_child(homeAli);
    current = homeAli;

}


int main() 
{


    
}