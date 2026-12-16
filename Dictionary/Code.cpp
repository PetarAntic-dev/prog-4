#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <random>
#include <algorithm>
#include <iterator>
#include <windows.h>
using namespace std;

struct TrieNode
{
    vector<TrieNode*> children;
    bool end;
    u8string c;
    static map<u8string,int> alphabet;
    static void setalphabet(map<u8string,int>&m)
    {
        alphabet=m;
    }
    static int size()
    {
        return alphabet.size();
    }
    // index of the 2-byte letter at s[i..i+1], or -1 if it is not in the alphabet
    // (find() is used instead of [] so unknown letters are NOT added to the map)
    static int index(const u8string& s,size_t i)
    {
        if(i+2>s.size()) return -1;
        auto it=alphabet.find(s.substr(i,2));
        if(it==alphabet.end()) return -1;
        return it->second;
    }
    static bool valid(const u8string& w)
    {
        if(w.empty()||w.size()%2!=0) return false;
        for(size_t i=0;i<w.size();i+=2)
            if(index(w,i)<0) return false;
        return true;
    }

    TrieNode()
    {
        end=false;
        children.assign(size(),nullptr);
        c=u8"#";
    }
    ~TrieNode()
    {
        for(auto p:children) delete p;
    }
    void put(const u8string& w,size_t i)
    {
        if(i>=w.size())
        {
            end=true;
            return;
        }
        int idx=index(w,i);
        if(children[idx]==nullptr)
        {
            children[idx]=new TrieNode();
            children[idx]->c=w.substr(i,2);
        }
        children[idx]->put(w,i+2);
    }
    vector<u8string> get() // all words under this node
    {
        vector<u8string> r;
        if(end)
        {
            r.push_back(u8"");
        }
        for(int i=0;i<size();i++)
        {
            if(children[i])
            {
                vector<u8string> v=children[i]->get();
                for(auto& u:v)
                {
                    r.push_back(children[i]->c+u);
                }
            }
        }
        return r;
    }
    void print(ofstream &out,const u8string &s,size_t j=0)
    {
        if(j>=s.size())
        {
            vector<u8string> v=get();
            for(auto &u:v)
            {
                out.write(reinterpret_cast<const char*>(s.data()),static_cast<streamsize>(s.size()));
                out.write(reinterpret_cast<const char*>(u.data()),static_cast<streamsize>(u.size()));
                out<<'\n';
            }
        }
        else
        {
            int idx=index(s,j);
            if(idx<0||children[idx]==nullptr) return;
            children[idx]->print(out,s,j+2);
        }
    }
};

map<u8string, int> TrieNode::alphabet;

struct Trie
{
    TrieNode* root;
    Trie(vector<u8string>& dict)
    {
        root=new TrieNode();
        for(auto& w:dict)
        {
            root->put(w,0);
        }
    }
    ~Trie()
    {
        delete root;
    }
    void search(ofstream& out,const u8string& s)
    {
        root->print(out,s);
    }
};

int main()
{
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    map<u8string, int> kirilica;
    u8string alphabet=u8"абвгдѓежзѕијклљмнњопрстќуфхцчџш";
    for(int i=0;i<31;i++) kirilica[alphabet.substr(2*i,2)]=i;
    TrieNode::setalphabet(kirilica);

    // read ALL valid words from dictionary.txt (the line count is no longer hardcoded)
    ifstream in("dictionary.txt",ios::binary);
    if(!in)
    {
        cerr<<"Could not open dictionary.txt\n";
        return 1;
    }
    vector<u8string> all;
    string st;
    bool first=true;
    while(getline(in,st))
    {
        if(first)
        {
            first=false;
            if(st.compare(0,3,"\xEF\xBB\xBF")==0) st.erase(0,3); // BOM
        }
        if(!st.empty()&&st.back()=='\r') st.pop_back();
        u8string s(st.begin(),st.end());
        if(TrieNode::valid(s)) all.push_back(s); // skips empty lines, Latin letters, digits...
    }
    in.close();
    if(all.empty())
    {
        cerr<<"No valid words in dictionary.txt\n";
        return 1;
    }

    // random 5000 distinct words, same seed 78
    mt19937 gen(78);
    vector<u8string> dict;
    sample(all.begin(),all.end(),back_inserter(dict),5000,gen);

    // the chosen words (dictionary.txt is now the input, so it is not overwritten)
    ofstream sampleOut("sample.txt",ios::binary);
    for(auto& s:dict)
    {
        sampleOut.write(reinterpret_cast<const char*>(s.data()),static_cast<streamsize>(s.size()));
        sampleOut<<'\n';
    }
    sampleOut.close();

    Trie T(dict);

    ofstream out("results.txt",ios::binary);
    while(getline(cin,st))
    {
        if(!st.empty()&&st.back()=='\r') st.pop_back();
        u8string s(st.begin(),st.end());
        T.search(out,s);
        out.flush();
    }
}
