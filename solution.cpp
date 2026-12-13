#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
#ifndef ENDT
#define ENDT 4.65
#define TSV 40.0
#define TEV 0.1
#define L0V 1.0
#define L1V 300.0
#endif

static char buf[1<<25]; int bp=0;
static double readNum(){
    while(buf[bp] && (unsigned char)buf[bp]<=' ') bp++;
    double v=0; while(isdigit((unsigned char)buf[bp])) v=v*10+(buf[bp++]-'0');
    if(buf[bp]=='.'){ bp++; double f=0,d=1; while(isdigit((unsigned char)buf[bp])){f=f*10+(buf[bp++]-'0'); d*=10;} v+=f/d; }
    return v;
}

int N,M; ll L0,B,constCost=0; double Qsum=0;
ll O[505],Pin[505],Pout[505];
float S[505][505],Rk[505][505];
vector<int> succ_[505],pred_[505];
int lo[505],hi[505];

bool canFill(const vector<int>& byLo,const vector<char>& done,const int* h,const int* l,int skip,int k){
    priority_queue<int,vector<int>,greater<int>> pq; size_t i=0;
    for(;k<N;k++){
        while(i<byLo.size() && l[byLo[i]]<=k){ int x=byLo[i++]; if(!done[x] && x!=skip) pq.push(h[x]); }
        if(pq.empty() || pq.top()<k) return false;
        pq.pop();
    }
    return true;
}

template<class Key> vector<int> build(bool rev,Key key){
    vector<int> l(N),h(N),deg(N),byLo(N),res;
    for(int i=0;i<N;i++){
        l[i]=rev?N-1-hi[i]:lo[i]; h[i]=rev?N-1-lo[i]:hi[i];
        deg[i]=(rev?succ_[i]:pred_[i]).size(); byLo[i]=i;
    }
    sort(byLo.begin(),byLo.end(),[&](int a,int b){return l[a]<l[b];});
    vector<char> done(N,0); int last=-1;
    for(int k=0;k<N;k++){
        vector<pair<double,int>> c;
        for(int x=0;x<N;x++) if(!done[x] && !deg[x] && l[x]<=k && h[x]>=k) c.push_back({key(last,x),x});
        sort(c.begin(),c.end());
        int pick=-1;
        for(auto& pr:c) if(canFill(byLo,done,h.data(),l.data(),pr.second,k+1)){pick=pr.second;break;}
        if(pick<0) return {};
        done[pick]=1; res.push_back(pick); last=pick;
        for(int y:(rev?pred_[pick]:succ_[pick])) deg[y]--;
    }
    if(rev) reverse(res.begin(),res.end());
    return res;
}

struct State{
    vector<int> p,pos; vector<ll> po,pp; ll cost=0; double G=0,E=0;
    void init(const vector<int>& order){
        p=order; pos.assign(N,0); po.assign(N+1,0); pp.assign(N+1,0);
        cost=constCost; G=E=0;
        for(int i=0;i<N;i++){
            int x=p[i]; pos[x]=i;
            cost+=Pin[x]*po[i];
            po[i+1]=po[i]+O[x]; pp[i+1]=pp[i]+Pin[x];
            if(i){G+=S[p[i-1]][x]; E+=Rk[p[i-1]][x];}
        }
    }
    void refresh(int a,int c){
        for(int i=a;i<c;i++){int x=p[i]; pos[x]=i; po[i+1]=po[i]+O[x]; pp[i+1]=pp[i]+Pin[x];}
    }
    double logScore() const{ return log(max(Qsum+G,1e-12)) - (double)cost/B - 0.002*E; }
};

int main(){
    auto start=chrono::steady_clock::now();
    auto elapsed=[&](){return chrono::duration<double>(chrono::steady_clock::now()-start).count();};
    size_t len=fread(buf,1,sizeof(buf)-1,stdin); buf[len]=0;
    N=(int)readNum(); L0=(ll)readNum(); B=(ll)readNum();
    for(int i=0;i<N;i++){
        double q=readNum(); Qsum+=q;
        O[i]=(ll)readNum(); Pin[i]=(ll)readNum(); Pout[i]=(ll)readNum();
        constCost+=Pin[i]*L0+Pout[i]*O[i];
    }
    for(int i=0;i<N;i++) for(int j=0;j<N;j++) S[i][j]=readNum();
    for(int i=0;i<N;i++) for(int j=0;j<N;j++) Rk[i][j]=readNum();
    M=(int)readNum();
    for(int e=0;e<M;e++){int u=(int)readNum()-1,v=(int)readNum()-1; succ_[u].push_back(v); pred_[v].push_back(u);}
    for(int i=0;i<N;i++){lo[i]=(int)readNum()-1; hi[i]=(int)readNum()-1;}
    if(N==1){puts("1");return 0;}

    {
        vector<int> deg(N),topo;
        for(int i=0;i<N;i++){deg[i]=pred_[i].size(); if(!deg[i]) topo.push_back(i);}
        for(size_t i=0;i<topo.size();i++) for(int v:succ_[topo[i]]) if(--deg[v]==0) topo.push_back(v);
        for(int u:topo) for(int v:succ_[u]) lo[v]=max(lo[v],lo[u]+1);
        for(int i=N-1;i>=0;i--){int u=topo[i]; for(int v:succ_[u]) hi[u]=min(hi[u],hi[v]-1);}
    }

    double G0=max(1.0,Qsum+60.0*(N-1));
    auto weight=[&](int a,int b){return S[a][b]/G0-0.002*Rk[a][b];};
    auto ratio=[&](int x){return (double)O[x]/Pin[x];};

    vector<vector<int>> starts;
    starts.push_back(build(false,[&](int,int x){return ratio(x);}));
    starts.push_back(build(true,[&](int,int x){return -ratio(x);}));
    for(double alpha:{0.0,0.05,0.5}){
        if(elapsed()>1.2) break;
        starts.push_back(build(false,[&](int last,int x){
            double w=last<0?0:weight(last,x);
            return -w+alpha*ratio(x)/50000.0;
        }));
    }
    State cur,tmp; bool have=false; double bestVal=0;
    for(auto& s:starts){
        if(s.empty()) continue;
        tmp.init(s);
        bool tf=tmp.cost<=B, cf=have && cur.cost<=B;
        double val=tf?tmp.logScore():-(double)tmp.cost;
        if(!have || (tf && !cf) || (tf==cf && val>bestVal)){cur=tmp; bestVal=val; have=true;}
    }

    const int K=min(15,N-1);
    vector<vector<int>> cand(N);
    for(int x=0;x<N;x++){
        vector<pair<double,int>> v;
        for(int y=0;y<N;y++) if(y!=x) v.push_back({-weight(x,y),y});
        partial_sort(v.begin(),v.begin()+K,v.end());
        for(int i=0;i<K;i++) cand[x].push_back(v[i].second);
    }

    mt19937 rng(12345);
    auto rnd=[&](int n){return (int)(rng()%n);};
    vector<double> logT(1<<16);
    for(int i=0;i<(1<<16);i++) logT[i]=log((i+0.5)/65536.0);

    bool feasible=cur.cost<=B;
    vector<int> best=cur.p;
    double bestScore=feasible?cur.logScore():-1e18;
    ll bestCost=cur.cost;

    const double END=ENDT, TS=TSV, TE=TEV, LAM0=L0V, LAM1=L1V;
    double t0=elapsed(),T=0,lam=0.1,QG=max(Qsum+cur.G,1e-3);
    for(ll it=0;;it++){
        if((it&1023)==0){
            double now=elapsed(); if(now>END) break;
            double f=min(1.0,(now-t0)/max(1e-9,END-t0));
            QG=max(Qsum+cur.G,1e-3);
            T=(TS/G0)*pow(TE/TS,f); lam=LAM0*pow(LAM1/LAM0,f);
        }
        auto accept=[&](double dG,double dE,ll dC){
            ll e0=max(0LL,cur.cost-B), e1=max(0LL,cur.cost+dC-B);
            double d=dG/max(QG+0.5*dG,1e-3)-(double)dC/B-0.002*dE-lam*(double)(e1-e0)/B;
            return d>=T*logT[rng()&65535];
        };
        auto commit=[&](){
            if(cur.cost<=B){
                feasible=true;
                double sc=cur.logScore();
                if(sc>bestScore+1e-12){bestScore=sc; best=cur.p; bestCost=cur.cost;}
            } else if(!feasible && cur.cost<bestCost){bestCost=cur.cost; best=cur.p;}
        };
        vector<int>& p=cur.p; vector<int>& pos=cur.pos;
        int type=rnd(10);
        if(type<8){
            int a,b,c;
            if(type<6){
                int x=rnd(N), y=cand[x][rnd(K)], i=pos[x], j=pos[y];
                int s=1+(rnd(4)?rnd(4):rnd(60));
                if(j>i+1){a=i+1; b=j; c=min(N,b+s);}
                else if(j<i){a=j; c=i+1; b=a+s; if(b>=c) b=a+1;}
                else continue;
            } else {
                int s=1+(rnd(2)?0:rnd(30)), t=1+(rnd(2)?rnd(8):rnd(N));
                if(rnd(2)) swap(s,t);
                if(s+t>N) continue;
                a=rnd(N-s-t+1); b=a+s; c=b+t;
            }
            double dG=0,dE=0;
            auto edge=[&](int u,int v,int sign){dG+=sign*S[u][v]; dE+=sign*Rk[u][v];};
            if(a>0){edge(p[a-1],p[a],-1); edge(p[a-1],p[b],1);}
            edge(p[b-1],p[b],-1); edge(p[c-1],p[a],1);
            if(c<N){edge(p[c-1],p[c],-1); edge(p[b-1],p[c],1);}
            ll dC=(cur.po[c]-cur.po[b])*(cur.pp[b]-cur.pp[a])-(cur.po[b]-cur.po[a])*(cur.pp[c]-cur.pp[b]);
            if(!accept(dG,dE,dC)) continue;
            bool ok=true;
            for(int i=a;i<b && ok;i++) if(i+(c-b)>hi[p[i]]) ok=false;
            for(int i=b;i<c && ok;i++) if(i-(b-a)<lo[p[i]]) ok=false;
            if(!ok) continue;
            if(b-a<=c-b){
                for(int i=a;i<b && ok;i++) for(int v:succ_[p[i]]) if(pos[v]>=b && pos[v]<c){ok=false;break;}
            } else {
                for(int i=b;i<c && ok;i++) for(int u:pred_[p[i]]) if(pos[u]>=a && pos[u]<b){ok=false;break;}
            }
            if(!ok) continue;
            rotate(p.begin()+a,p.begin()+b,p.begin()+c);
            cur.refresh(a,c); cur.G+=dG; cur.E+=dE; cur.cost+=dC;
            commit();
        } else {
            int i,j;
            if(rnd(2)){int x=rnd(N); int y=cand[x][rnd(K)]; i=pos[x]+1; j=pos[y];}
            else {i=rnd(N); j=rnd(N);}
            if(i>=N) continue;
            if(i>j) swap(i,j);
            if(j-i<2) continue;
            int u=p[i],v=p[j];
            if(lo[v]>i || hi[u]<j) continue;
            double dG=0,dE=0;
            auto edge=[&](int x,int y,int sign){dG+=sign*S[x][y]; dE+=sign*Rk[x][y];};
            if(i>0){edge(p[i-1],u,-1); edge(p[i-1],v,1);}
            edge(u,p[i+1],-1); edge(v,p[i+1],1);
            edge(p[j-1],v,-1); edge(p[j-1],u,1);
            if(j+1<N){edge(v,p[j+1],-1); edge(u,p[j+1],1);}
            ll Om=cur.po[j]-cur.po[i+1], Pm=cur.pp[j]-cur.pp[i+1];
            ll dC=Pm*(O[v]-O[u])+Om*(Pin[u]-Pin[v])+O[v]*Pin[u]-O[u]*Pin[v];
            if(!accept(dG,dE,dC)) continue;
            bool ok=true;
            for(int w:succ_[u]) if(pos[w]>i && pos[w]<=j){ok=false;break;}
            for(int w:pred_[v]) if(pos[w]>=i && pos[w]<j){ok=false;break;}
            if(!ok) continue;
            swap(p[i],p[j]);
            cur.refresh(i,j+1); cur.G+=dG; cur.E+=dE; cur.cost+=dC;
            commit();
        }
    }
    string out;
    for(int i=0;i<N;i++){out+=to_string(best[i]+1); out+=i+1<N?' ':'\n';}
    fputs(out.c_str(),stdout);
}