#include <iostream>
using namespace std;

bool isPrimeNumber(int n)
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
    int T; cin>>T;
    while(T--)
    {
        int n; cin>>n;
        bool found=false;

        for(int p=2;p*2<=n;p++)
        {
            if(isPrimeNumber(p))
            {
                if(isPrimeNumber(n-p))
                {
                    cout<<n<<" = "<<p<<" + "<<n-p<<endl;
                    found=true;
                    break;
                }
            }
        }
        if(!found)cout<<-1<<endl;
    }
}
