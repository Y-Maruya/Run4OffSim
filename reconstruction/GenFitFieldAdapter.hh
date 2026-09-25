#ifndef SIMCAL_GENFIT_FIELD_ADAPTER_HH
#define SIMCAL_GENFIT_FIELD_ADAPTER_HH
#include "MuonFieldModel.hh"
#include <AbsBField.h>
#include <TVector3.h>
namespace SimCalModule {
class GenFitFieldAdapter final : public genfit::AbsBField {
public:
    explicit GenFitFieldAdapter(MuonFieldModel model) : model_(model) {}
    // GenFit position is cm, result kGauss. The model uses mm and tesla.
    TVector3 get(const TVector3& cm) const override {
        auto field=model_.Evaluate({cm.X()*10,cm.Y()*10,cm.Z()*10});
        return {field.x*10,field.y*10,field.z*10};
    }
private:
    MuonFieldModel model_;
};
}
#endif
