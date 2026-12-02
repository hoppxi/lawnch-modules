#include "cliphist.hpp"
#include "host_util.hpp"

#include <algorithm>
#include <cctype>
#include <fcntl.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>

namespace Lawnch::Modules::Clipboard {

namespace {

bool is_numeric_id(const std::string &s) {
  return !s.empty() && std::all_of(s.begin(), s.end(), [](unsigned char c) {
    return std::isdigit(c);
  });
}

} // namespace

bool list_cliphist(const LawnchHostApi *host, std::vector<ClipEntry> &out,
                   std::string &out_error) {
  out.clear();
  out_error.clear();

  int pipefd[2];
  if (::pipe(pipefd) != 0) {
    out_error = "pipe() failed";
    return false;
  }

  pid_t pid = ::fork();
  if (pid < 0) {
    ::close(pipefd[0]);
    ::close(pipefd[1]);
    out_error = "fork() failed";
    return false;
  }

  if (pid == 0) {
    ::close(pipefd[0]);
    ::dup2(pipefd[1], STDOUT_FILENO);
    ::close(pipefd[1]);
    int devnull = ::open("/dev/null", O_WRONLY);
    if (devnull >= 0) {
      ::dup2(devnull, STDERR_FILENO);
      ::close(devnull);
    }
    char *const argv[] = {const_cast<char *>("cliphist"),
                          const_cast<char *>("list"), nullptr};
    ::execvp("cliphist", argv);
    ::_exit(127);
  }

  ::close(pipefd[1]);
  std::string output;
  char buf[4096];
  ssize_t n = 0;
  while ((n = ::read(pipefd[0], buf, sizeof(buf))) > 0) {
    output.append(buf, static_cast<size_t>(n));
  }
  ::close(pipefd[0]);

  int status = 0;
  ::waitpid(pid, &status, 0);
  if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
    out_error = "cliphist command unavailable or exited with error";
    Common::log_msg(host, "ClipboardModule", LAWNCH_MOD_LOG_WARNING, out_error);
    return false;
  }

  std::stringstream ss(output);
  std::string line;
  while (std::getline(ss, line)) {
    size_t tab = line.find('\t');
    if (tab == std::string::npos)
      continue;

    std::string id = line.substr(0, tab);
    if (!is_numeric_id(id))
      continue;

    ClipEntry entry;
    entry.id = std::move(id);
    entry.preview = line.substr(tab + 1);
    out.push_back(std::move(entry));
  }

  return true;
}

} // namespace Lawnch::Modules::Clipboard
