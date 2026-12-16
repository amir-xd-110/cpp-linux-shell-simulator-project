#include <iostream>
#include <string>
#include <vector>
#include <map>

using namespace std;

class Command
{
    public:
        virtual ~Command() {}
        virtual void execute(vector<string> args) = 0;
};
//example command
class PwdCommand : public Command
{
    public:
        void execute(vector<string> args) override
        {
            cout << "Executing pwd command" << endl;
        }
};
class ExitCommand : public Command
{
    public:
        void execute(vector<string> args) override
        {
            exit(0);
        }
};

class Shell
{
    public:
        Shell(string username, string hostname, string currentAddress);

        void displayPath();
        void Tokenizer(string command);
        string TildeExpansion(string command);
        void executeCommand();
    private:
        string username;
        string hostname;
        string currentAddress;
        vector<string> tokens;
        map<string, Command*> commands;
};

Shell::Shell(string username, string hostname, string currentAddress)
{
    this->username = username;
    this->hostname = hostname;
    this->currentAddress = currentAddress;

    //example
    commands["pwd"] = new PwdCommand();
    commands["exit"] = new ExitCommand();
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

    string cmdName = tokens[0]; // کلمه اول می‌شود اسم دستور

    if (commands.find(cmdName) != commands.end())
    {
        commands[cmdName]->execute(tokens); // اجرای دستور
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
            if (!token.empty()) // این شرط برای اینه که اگر توکن خالی بود، به لیست اضافه نشه و فقط وقتی توکن پر بود، به لیست اضافه بشه
                                // مگه توکن میتونه خالی باشه؟ بله، وقتی که چند تا فاصله پشت سر هم باشه، توکن خالی میشه و نباید به لیست اضافه بشه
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
    if (!token.empty()) //برای آخرین کلمه، چون بعد از آخرین کلمه فاصله یا تب نیست، باید این شرط رو اضافه کنیم تا آخرین کلمه هم به لیست اضافه بشه
    {
        tokens.push_back(TildeExpansion(token));
    }
}
int main()
{
    Shell shell("user", "localhost", "/home/user");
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