#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>       
#include <csignal>  

#include <cstdlib>      
#include <dirent.h>     
#include <readline/readline.h>   
#include <readline/history.h>   
#include <limits.h>     

using namespace std;

struct Command {
    vector<string> args;
    string input_file;
    string output_file;
    bool append = false;
    bool background = false; 
};

#define GREEN  "\033[1;32m"
#define RED    "\033[1;31m"
#define RESET  "\033[0m"

// history
vector<string> shell_history;
const string shell_history_FILE = ".shell_history";

void load_shell_history() {
    ifstream infile(shell_history_FILE);
    string line;
    while (getline(infile, line)) {
        if (!line.empty())
            shell_history.push_back(line);
    }
}

void save_shell_history() {
    ofstream outfile(shell_history_FILE, ios::trunc);
    for (const string& cmd : shell_history)
        outfile << cmd << "\n";
}

void show_shell_history() {
    for (size_t i = 0; i < shell_history.size(); ++i)
        cout << (i + 1) << "  " << shell_history[i] << endl;
}

void clear_shell_history() {
    shell_history.clear();
    ofstream outfile(shell_history_FILE, ios::trunc);
    outfile.close();
    cout << "history cleared.\n";
}

bool expand_shell_history(string& line) {
    if (line.empty() || line[0] != '!') return true;

    string rest = line.substr(1);
    if (rest.empty()) {
        cout << "Usage: !<number>\n";
        return false;
    }

    for (char c : rest) {
        if (!isdigit(c)) {
            cout << "Invalid history format. Use !n\n";
            return false;
        }
    }

    int index = stoi(rest);
    if (index < 1 || index > (int)shell_history.size()) {
        cout << "No such history index.\n";
        return false;
    }

    line = shell_history[index - 1];
    cout << line << endl;
    return true;
}

// pipe
Command parse_segment(const string& segment) {
    Command cmd;
    istringstream iss(segment);
    string token;
    vector<string> tokens;

    while (iss >> token)
        tokens.push_back(token);

    for (size_t i = 0; i < tokens.size(); ++i) {
        if (tokens[i] == ">") {
            if (i + 1 < tokens.size()) {
                cmd.output_file = tokens[i + 1];
                cmd.append = false;
                i++;
            } else {
                cerr << RED << "Syntax error: missing file after >" << RESET << endl;
                cmd.args.clear();
                return cmd;
            }
        } else if (tokens[i] == ">>") {
            if (i + 1 < tokens.size()) {
                cmd.output_file = tokens[i + 1];
                cmd.append = true;
                i++;
            } else {
                cerr << RED << "Syntax error: missing file after >>" << RESET << endl;
                cmd.args.clear();
                return cmd;
            }
        } else if (tokens[i] == "<") {
            if (i + 1 < tokens.size()) {
                cmd.input_file = tokens[i + 1];
                i++;
            } else {
                cerr << RED << "Syntax error: missing file after <" << RESET << endl;
                cmd.args.clear();
                return cmd;
            }
        } else if (tokens[i] == "&") {
            cmd.background = true;   
        } else {
            cmd.args.push_back(tokens[i]);
        }
    }
    return cmd;
}

void exec_single_command(Command& cmd) {

    if (!cmd.input_file.empty()) {
        int fd = open(cmd.input_file.c_str(), O_RDONLY);
        if (fd < 0) {
            cerr << RED << "Error: cannot open input file '" << cmd.input_file << "'" << RESET << endl;
            exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }


    if (!cmd.output_file.empty()) {
        int flags = O_WRONLY | O_CREAT;
        if (cmd.append) flags |= O_APPEND;
        else flags |= O_TRUNC;
        int fd = open(cmd.output_file.c_str(), flags, 0644);
        if (fd < 0) {
            cerr << RED << "Error: cannot open output file '" << cmd.output_file << "'" << RESET << endl;
            exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }


    vector<char*> c_args(cmd.args.size() + 1, nullptr);
    for (size_t i = 0; i < cmd.args.size(); ++i)
        c_args[i] = const_cast<char*>(cmd.args[i].c_str());

    execvp(c_args[0], c_args.data());
    cerr << RED << "Error: command not found: " << cmd.args[0] << RESET << endl;
    exit(1);
}


void execute_line(string& line) {

    bool has_pipe = (line.find('|') != string::npos);


    vector<string> segments;
    if (has_pipe) {
        istringstream whole(line);
        string seg;
        while (getline(whole, seg, '|')) {
            segments.push_back(seg);
        }
    } else {
        segments.push_back(line);
    }


    vector<Command> commands;
    for (const string& seg : segments) {
        Command cmd = parse_segment(seg);
        if (cmd.args.empty()) return;
        commands.push_back(cmd);
    }


    if (commands.size() == 1 && !commands[0].args.empty()) {
        string cmd_name = commands[0].args[0];
        if (cmd_name == "history") {
            shell_history.push_back(line);
            save_shell_history();
            show_shell_history();
            return;
        }
        if (cmd_name == "clearhistory") {
            clear_shell_history();
            save_shell_history();   
            return;
        }
        if (cmd_name == "exit") {
            save_shell_history();
            cout << "Bye!\n";
            exit(0);
        }
        if (cmd_name == "cd") {
            string dir = (commands[0].args.size() > 1) ? commands[0].args[1] : 
                         (getenv("HOME") ? getenv("HOME") : "/");
            if (chdir(dir.c_str()) != 0) {
                cerr << RED << "cd: " << dir << ": No such file or directory" << RESET << endl;
            }
            shell_history.push_back(line);
            save_shell_history();   
            return;
        }
        
    }


    shell_history.push_back(line);
    save_shell_history(); 

    bool is_background = false;
    if (!commands.empty()) {
        is_background = commands.back().background;
    }

    
    int num_cmds = commands.size();
    int prev_pipe_read = -1;
    vector<pid_t> pids;

    for (int i = 0; i < num_cmds; ++i) {
        int pipefd[2] = {-1, -1};

        if (i < num_cmds - 1) {
            if (pipe(pipefd) == -1) {
                cerr << RED << "Error: pipe creation failed" << RESET << endl;
                return;
            }
        }

        pid_t pid = fork();
        if (pid == 0) {

            if (i > 0) {
                dup2(prev_pipe_read, STDIN_FILENO);
                close(prev_pipe_read);
            }
            if (i < num_cmds - 1) {
                dup2(pipefd[1], STDOUT_FILENO);
                close(pipefd[1]);
                close(pipefd[0]);
            }

            exec_single_command(commands[i]);

        } else if (pid < 0) {
            cerr << RED << "Error: fork failed" << RESET << endl;
            return;
        } else {
            pids.push_back(pid);
            if (i > 0) {
                close(prev_pipe_read);
            }
            if (i < num_cmds - 1) {
                close(pipefd[1]);
                prev_pipe_read = pipefd[0];
            } else {
                prev_pipe_read = -1;
            }
        }
    }


    if (!is_background) {
        for (pid_t p : pids) {
            waitpid(p, nullptr, 0);
        }
    } else {
        cout << "[" << pids[0] << "] running in background\n";

        signal(SIGCHLD, SIG_IGN);
    }

}

char* command_generator(const char* text, int state) {
    static vector<string> matches;
    static size_t index;
    
    if (state == 0) {
        matches.clear();
        index = 0;
        
        DIR* dir = opendir(".");
        if (dir) {
            struct dirent* entry;
            while ((entry = readdir(dir)) != nullptr) {
                string name = entry->d_name;
                if (name == "." || name == "..") continue;
                if (name.find(text) == 0) {
                    if (entry->d_type == DT_DIR) name += "/";
                    matches.push_back(name);
                }
            }
            closedir(dir);
        }
    }
    
    if (index < matches.size()) {
        return strdup(matches[index++].c_str());
    }
    return nullptr;
}

char** my_completion(const char* text, int start, int end) {

    if (start == 0) {
        rl_attempted_completion_over = 1;
        return rl_completion_matches(text, command_generator);
    }

    rl_attempted_completion_over = 1;
    return rl_completion_matches(text, rl_filename_completion_function);
}



int main() {
    load_shell_history();

    for (const string& cmd : shell_history) {
        add_history(cmd.c_str());
    }

    rl_attempted_completion_function = my_completion;
    
    char cwd[PATH_MAX];

    while (true) {
        string prompt;
        if (getcwd(cwd, sizeof(cwd)) != nullptr) {
            prompt = string(GREEN) + string(cwd) + " $ " + RESET;
        } else {
            prompt = string(GREEN) + "$ " + RESET;
        }

        char* input = readline(prompt.c_str());
        if (!input) {
            save_shell_history();
            cout << "\nBye!\n";
            break;
        }

        string line(input);
        free(input);

        if (line.empty()) continue;

        while (!line.empty() && isspace(line.back()))
            line.pop_back();

        if (!line.empty() && (line.back() == '>' || line.back() == '<')) {
            cerr << RED << "Syntax error: missing file after " << line.back() << RESET << endl;
            continue;
        }

        add_history(line.c_str());


        if (!expand_shell_history(line)) continue;

 
        // shell_history.push_back(line);
        execute_line(line);   
    }

    return 0;
}
