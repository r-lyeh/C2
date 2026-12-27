// -*- mode: c++ -*-
// $Id$
// http://www.bagley.org/~doug/shootout/
// By Tamás Benkõ

#include <cstdio>
#include <cctype>
#include <cstring>
#include <vector>
#include <algorithm>
#include <string>
#include <unordered_map>

// The word list is a file, read n times, and the words go in an unordered_map<string, int>: the original's
// map<char const *, int> compared addresses, so it never found a word again

using namespace std;

int const bufsize = 4096;
int const wsize = 64;

class word_reader
{
    int ws;
    char buf[bufsize+1], *bptr, *word;
    FILE *input;

    bool fill();

public:
    word_reader(FILE *i): ws(wsize), bptr(buf), word(new char[ws+1]), input(i)
	{*bptr = *word = '\0';}
    int operator()(char const **);
};

inline bool word_reader::fill()
{
    int nread = fread(buf, sizeof(char), bufsize, input);
    buf[nread] = '\0';
    bptr = buf;
    return nread > 0;
}

int word_reader::operator()(char const **w)
{
    int len = 0;
    char c;
    while (*bptr || fill()) {
	if (isalpha(c = *bptr++)) {
	    word[len] = tolower(c);
	    if (++len == ws) {
		char *nword = new char[(ws *= 2)+1];
		memcpy(nword, word, len);
		delete[] word;
		word = nword;
	    }
	}
	else if (len > 0) break;
    }
    *w = word;
    word[len] = '\0';
    return len;
}

int main(int argc, char **argv)
{
    unordered_map<string, int> hist;
    for (int n = argc > 2 ? atoi(argv[2]) : 1; n > 0; n--) {
	FILE *f = fopen(argv[1], "rb");
	word_reader wr(f);
	const char *w;
	while (wr(&w) > 0) ++hist[w];
	fclose(f);
    }

    vector<pair<string, int>> v(hist.begin(), hist.end());
    sort(v.begin(), v.end(), [](const auto &a, const auto &b) { return a.second != b.second ? a.second > b.second : a.first > b.first; });
    for (size_t i = 0; i < v.size(); ++i)
	printf("%7d\t%s\n", v[i].second, v[i].first.c_str());
    return 0;
}
