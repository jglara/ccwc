# Coding challenges

This is a clone of the Unix command line tool wc. See https://codingchallenges.fyi/challenges/challenge-wc/

I Tried to use Modern c++ with C++23 features, like
- std::expected for error handling
- ranges and views to iterate over input stream in one pass
- std::variant for the different counting options

For the part of locale I tried using https://en.cppreference.com/w/c/string/multibyte/mbrtowc, but I could not make it work like wc -m; it gave a different count; so I had to ask chatgpt for help; so CharCounter implementation credit goes to chatgpt.

