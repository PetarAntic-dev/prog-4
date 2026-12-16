#include <cstring>
#include <iostream>
using namespace std;

bool IsPrimeNumber(int n)
{
    if(n<=1)return false;
    for(int i=2;i*i<=n;i++)
    {
        if(n%i==0)return false;
    }
    return true;
}

int main()
{
    int cntPrDiv[3001];
    memset(cntPrDiv,0,sizeof(cntPrDiv));
    for(int i=2;i<=3000;i++)
    {
        if(IsPrimeNumber(i))
        {
            for(int j=i;j<=3000;j+=i)cntPrDiv[j]++;
        }
    }
    int n; cin>>n;
    int ans=0;
    for(int i=1;i<=n;i++)
    {
        if(cntPrDiv[i]==2)ans++;
    }
    cout<<ans<<endl;
}
