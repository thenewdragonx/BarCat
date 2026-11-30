#pragma once
#include <array>
#include <algorithm>
#include <vector>
#include <cstdint>
namespace bc {
using Word=std::array<int,16>;
// Расширенный RS над GF(16), полином x^4+x+1.
constexpr int mulRaw(int a,int b){int r=0;while(b){if(b&1)r^=a;b>>=1;a<<=1;if(a&16)a^=19;}return r;}
inline constexpr auto multiplication=[] {std::array<std::array<int,16>,16> t{};for(int a=0;a<16;++a)for(int b=0;b<16;++b)t[a][b]=mulRaw(a,b);return t;}();
inline constexpr int mul(int a,int b){return multiplication[a][b];}
constexpr int power(int a,int n){int r=1;while(n--)r=mul(r,a);return r;}
inline constexpr auto coefficients=[] {std::array<std::array<int,16>,4> t{};for(int r=0;r<4;++r)for(int j=0;j<16;++j)t[r][j]=power(j,r);return t;}();
using Syndrome=std::array<int,4>;
inline Syndrome syndrome(const Word &w){Syndrome s{};for(int r=0;r<4;++r)for(int j=0;j<16;++j)s[r]^=mul(w[j],coefficients[r][j]);return s;}
inline bool fix(Word &w,const std::vector<int>& p,const Syndrome *cached=nullptr){
 if(p.size()>4) return false;
 std::array<bool,16> used{};
 for(int i:p){if(i<0||i>=16||used[i])return false;used[i]=true;}
 for(int v:w)if(v<0||v>15)return false;
 int a[4][5]={}; int n=int(p.size());
 const auto syn=cached?*cached:syndrome(w);
 for(int v:syn)if(v<0||v>15)return false;
 for(int r=0;r<4;++r){a[r][n]=syn[r];for(int j=0;j<n;++j)a[r][j]=coefficients[r][p[j]];}
 for(int j=0;j<n;++j){int k=j;while(k<4&&!a[k][j])++k;if(k==4)return false;for(int c=0;c<=n;++c)std::swap(a[j][c],a[k][c]);int inv=power(a[j][j],14);for(int c=0;c<=n;++c)a[j][c]=mul(a[j][c],inv);for(int r=0;r<4;++r)if(r!=j){int f=a[r][j];for(int c=0;c<=n;++c)a[r][c]^=mul(f,a[j][c]);}}
 for(int r=n;r<4;++r)if(a[r][n])return false;
 for(int j=0;j<n;++j)w[p[j]]^=a[j][n];return true;
}
inline Word encode(uint64_t data){Word w{};for(int i=0;i<12;++i)w[i]=(data>>(44-4*i))&15;fix(w,{12,13,14,15});return w;}
inline bool decode(Word &w,const std::vector<int>& er){if(er.size()>4)return false;std::array<bool,16> used{};for(int i:er){if(i<0||i>=16||used[i])return false;used[i]=true;}for(int v:w)if(v<0||v>15)return false;const auto syn=syndrome(w);auto attempt=[&](std::vector<int> p){Word v=w;if(!fix(v,p,&syn))return false;w=v;return true;};if(attempt(er))return true;auto free=[&](int i){for(int j:er)if(i==j)return false;return true;};if(er.size()<=2)for(int i=0;i<16;++i)if(free(i)){auto p=er;p.push_back(i);if(attempt(p))return true;}if(er.empty())for(int i=0;i<16;++i)for(int j=i+1;j<16;++j)if(attempt({i,j}))return true;return false;}
}
