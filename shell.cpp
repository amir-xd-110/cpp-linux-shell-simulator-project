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

    private:
        string username;
        string hostname;
        string currentAddress;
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
    if (currentAddress.substr(0, 5) == "/home")
    {
        currentAddress = "~" + currentAddress.substr(5);
    }
    if (tokens.size() == 0)
    {
        cout << username << "@" << hostname << ":" << currentAddress << "$ ";
    }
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
                tokens.push_back(token);
                token.clear();
            }
        }
        else if (c == '\t')
        {
            if (!token.empty())
            {
                tokens.push_back(token);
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
        tokens.push_back(token);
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