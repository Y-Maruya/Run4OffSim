void muon_gfaser(){
    TFile *f = new TFile("muon.gfaser.root","RECREATE");
    TTree *t = new TTree("gFaser","gFaser");
    double vx, vy, vz;
    std::vector<double> px;
    std::vector<double> py;
    std::vector<double> pz;
    std::vector<double> E;
    std::vector<int> pdgc;
    std::vector<int> firstMother;
    std::vector<int> status;
    t->Branch("vx",&vx);
    t->Branch("vy",&vy);
    t->Branch("vz",&vz);
    t->Branch("px",&px);
    t->Branch("py",&py);
    t->Branch("pz",&pz);
    t->Branch("E",&E);
    t->Branch("pdgc",&pdgc);
    t->Branch("firstMother",&firstMother);
    t->Branch("status",&status);
    for(int i=0;i<100000;i++){
        px.clear();
        py.clear();
        pz.clear();
        E.clear();
        pdgc.clear();
        firstMother.clear();
        status.clear();
        vx = 0.85;
        vy = 0.33;
        vz = 5.0;
        double energy = gRandom->Exp(500.);
        px.push_back(0);
        py.push_back(0);
        pz.push_back(sqrt(energy*energy-pow(0.10566,2)));
        E.push_back(energy);
        pdgc.push_back(13);
        firstMother.push_back(0);
        status.push_back(1);
        t->Fill();
    }
    f->Write();
    f->Close();
}