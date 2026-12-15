#include <iostream>
#include <string>
#include <vector>

using namespace std;

class Shell
{
    public:
        Shell(string username, string hostname, string currentAddress);

        void displayPath();
        void Tokenizer(string command);
        string TildeExpansion(string command);
    private:
        string username;
        string hostname;
        string currentAddress;
        const string homeDir  = "/home/"+ username;
        vector<string> tokens;
};

Shell::Shell(string username, string hostname, string currentAddress)
{
    this->username = username;
    this->hostname = hostname;
    this->currentAddress = currentAddress;
}

void Shell::displayPath()
{
    int sizeHomeDir = homeDir.size();
    if (currentAddress.substr(0, sizeHomeDir) == homeDir)
    {
        currentAddress = "~" + currentAddress.substr(sizeHomeDir);
    }
    if (tokens.size() == 0)
    {
        cout << username << "@" << hostname << ":" << currentAddress << "$ ";
    }
}

string Shell::TildeExpansion(string token)
{
    if (token[0] == '~')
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
        shell.Tokenizer(prompt);
        shell.displayPath();
    }
}