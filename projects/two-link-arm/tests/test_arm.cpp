#define main original_arm_main
#include "../main.cpp"
#undef main
#include <string>
int main() {
    int failed=0, total=0;
    auto check=[&](const std::string& name,double actual,double expected){
        ++total;
        if (!std::isfinite(actual) || std::abs(actual-expected)>1e-5+1e-6*std::abs(expected)) {
            ++failed; std::cerr<<"FAIL ["<<name<<"] "<<actual<<" expected "<<expected<<'\n';
        }
    };
    check("relative.tip.x",forwardKinematics(90,-90).tip.x,1);
    check("relative.tip.y",forwardKinematics(90,-90).tip.y,2);
    constexpr double rad=3.14159265358979323846/180;
    const float angles[]={-180,-135,-90,-45,0,30,45,90,135,180};
    for(float a:angles) for(float b:angles) {
        auto q=forwardKinematics(a,b);
        auto periodic=forwardKinematics(a+360,b-360);
        double x=2*std::cos(a*rad), y=2*std::sin(a*rad);
        check("elbow.x",q.elbow.x,x); check("elbow.y",q.elbow.y,y);
        check("tip.x",q.tip.x,x+std::cos((a+b)*rad));
        check("tip.y",q.tip.y,y+std::sin((a+b)*rad));
        check("length1",std::hypot(q.elbow.x,q.elbow.y),2);
        check("length2",std::hypot(q.tip.x-q.elbow.x,q.tip.y-q.elbow.y),1);
        double reach=std::hypot(q.tip.x,q.tip.y);
        check("workspace",reach,std::fmax(1.,std::fmin(3.,reach)));
        check("periodic.elbow.x",periodic.elbow.x,q.elbow.x);
        check("periodic.elbow.y",periodic.elbow.y,q.elbow.y);
        check("periodic.tip.x",periodic.tip.x,q.tip.x);
        check("periodic.tip.y",periodic.tip.y,q.tip.y);
        for(float delta : {360.f, -360.f}) {
            const auto shoulderPeriodic=forwardKinematics(a+delta,b);
            const auto elbowPeriodic=forwardKinematics(a,b+delta);
            const std::string suffix=delta>0?".plus360":".minus360";
            check("periodic.shoulder.elbow.x"+suffix,shoulderPeriodic.elbow.x,q.elbow.x);
            check("periodic.shoulder.elbow.y"+suffix,shoulderPeriodic.elbow.y,q.elbow.y);
            check("periodic.shoulder.tip.x"+suffix,shoulderPeriodic.tip.x,q.tip.x);
            check("periodic.shoulder.tip.y"+suffix,shoulderPeriodic.tip.y,q.tip.y);
            check("periodic.elbowJoint.elbow.x"+suffix,elbowPeriodic.elbow.x,q.elbow.x);
            check("periodic.elbowJoint.elbow.y"+suffix,elbowPeriodic.elbow.y,q.elbow.y);
            check("periodic.elbowJoint.tip.x"+suffix,elbowPeriodic.tip.x,q.tip.x);
            check("periodic.elbowJoint.tip.y"+suffix,elbowPeriodic.tip.y,q.tip.y);
        }
    }
    std::cout<<total-failed<<"/"<<total<<" scalar checks passed\n";
    return failed?1:0;
}
