#define main project_entry
#include "../src/main.cpp"
#undef main
#include <set>
#include <cassert>

template<class T>
void measure(T& t,void(T::*insert)(const string&),int(T::*search)(const string&)const,int(T::*height)()const,const vector<string>& w,const vector<string>& q){
    using Clock=chrono::steady_clock;
    auto start=Clock::now();
    for(auto& x:w)(t.*insert)(x);
    auto mid=Clock::now();
    long long sum=0;
    for(auto& x:q)sum+=(t.*search)(x);
    auto stop=Clock::now();
    assert(sum==3LL*(long long)q.size());
    cout<<msBetween(start,mid)<<' '<<msBetween(mid,stop)<<' '<<(t.*height)()<<' '<<sum<<endl;
}

void timing(){
    mt19937 g(4921);
    set<string> keys;
    while(keys.size()<30000){
        string x(4+g()%17,'a');
        for(auto& c:x)c+=g()%26;
        keys.insert(x);
    }
    vector<string> pool(keys.begin(),keys.end());
    shuffle(pool.begin(),pool.end(),g);
    for(int n:{3000,30000}){
        vector<string> w;
        for(int j=0;j<3;j++)w.insert(w.end(),pool.begin(),pool.begin()+n);
        auto q=w;
        shuffle(q.begin(),q.end(),g);
        for(int ordered:{1,0}){
            if(ordered&&n>3000)continue;
            if(ordered)sort(w.begin(),w.end());else shuffle(w.begin(),w.end(),g);
            vector<int> modes={-1,0,10007};
            if(n==30000)modes.insert(modes.end(),{307,30011,60013});
            for(int r=0;r<7;r++){
                shuffle(modes.begin(),modes.end(),g);
                for(int m:modes){
                    cout<<ordered<<' '<<n<<' '<<m<<' '<<r<<' ';
                    if(m<0){BiSortTree t;measure(t,&BiSortTree::InsertBST,&BiSortTree::SearchBST,&BiSortTree::heightBST,w,q);}
                    else if(!m){AVLTree t;measure(t,&AVLTree::InsertAVL,&AVLTree::SearchAVL,&AVLTree::heightAVL,w,q);}
                    else{HashTable t(m);measure(t,&HashTable::InsertHash,&HashTable::SearchHash,&HashTable::maxChainLength,w,q);}
                }
            }
        }
    }
}

int main(int argc,char** argv){
    cout<<setprecision(17);
    if(argc==1){timing();return 0;}
    for(int i=1;i<argc;i++){
        vector<string> words;
        assert(readWords(argv[i],words));
        BiSortTree b;AVLTree a;HashTable h(1),j(2),k(7),l;
        for(auto& x:words){
            b.InsertBST(x);a.InsertAVL(x);
            for(auto t:{&h,&j,&k,&l})t->InsertHash(x);
        }
        cout<<"F "<<argv[i]<<' '<<words.size()<<' '<<b.sizeBST()<<' '<<a.sizeAVL();
        for(auto t:{&h,&j,&k,&l})cout<<' '<<t->sizeHash();
        for(auto t:{&h,&j,&k})cout<<' '<<t->collisions();
        cout<<endl;
        set<string> keys(words.begin(),words.end());
        keys.insert("absentprobe");
        for(auto& x:keys){
            cout<<"W "<<x<<' '<<b.SearchBST(x)<<' '<<a.SearchAVL(x);
            for(auto t:{&h,&j,&k,&l})cout<<' '<<t->SearchHash(x);
            cout<<endl;
        }
    }
    vector<Document> docs;
    assert(loadCorpus("data/corpus",docs));
    int n=docs.size();
    HashTable df;buildDF(docs,df);
    for(auto& d:docs){
        auto twice=d;
        twice.total*=2;
        for(auto& x:twice.counts)x.num*=2;
        auto w=toTfIdf(d,df,n),v=toTfIdf(twice,df,n);
        for(size_t i=0;i<w.size();i++)cout<<"V "<<d.name<<' '<<w[i].str<<' '<<w[i].weight<<' '<<v.at(i).weight<<endl;
        for(auto& e:docs){
            auto z=toTfIdf(e,df,n);
            cout<<"P "<<d.name<<' '<<e.name<<' '<<cosineMerge(d.counts,e.counts)<<' '<<cosineWeight(w,z)<<' '<<cosineWeight(v,z)<<endl;
        }
        for(int k=0;k<=13;k++){
            int skipped;
            auto result=topK(d,docs,df,n,k,skipped);
            cout<<"T "<<d.name<<' '<<k<<' '<<skipped;
            for(auto& x:result)cout<<' '<<x.name<<' '<<x.score;
            cout<<endl;
        }
    }
    mt19937 g(7351);
    for(int r=0;r<1000;r++){
        MinHeap h;
        vector<pair<double,string>> a;
        int len=1+g()%250;
        for(int i=0;i<len;i++){
            double x=(g()%31)/30.;
            string name=to_string(i);
            h.Push({name,x});a.emplace_back(x,name);
        }
        sort(a.begin(),a.end(),[](auto& x,auto& y){return x.first==y.first?x.second>y.second:x.first<y.first;});
        for(auto& x:a){
            assert(!h.empty()&&h.Top().score==x.first&&h.Top().name==x.second);
            h.Pop();
        }
        assert(h.empty());
        cout<<"H "<<r<<' '<<len<<endl;
    }
}

