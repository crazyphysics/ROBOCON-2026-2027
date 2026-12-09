#include "br_brain/mission_strategy.h"


#include <limits>
#include <vector>
#include <algorithm>
#include <cmath>

MissionStrategy::MissionStrategy(WorldModel* world_model) : world_model(world_model) {}


// ═══ 贪心分层(2026-12-07): 只改打分权重 候选池/Propose/argmax 框架不动 ═══
// 排序 = 层基分 >> 层内真实分值: 本层点位没有可建动作了 自然轮到下一层(无需额外状态)
// 层差>=200 远大于层内真实分差(<=160)与全场最远路费(~24) → 优先级是硬的
namespace
{
    constexpr double TIER_EXCLUSIVE = 1000.0;   // 自家专属建造点(两块地+天块 全周期)
    constexpr double TIER_L1_SHARED = 500.0;    // L1公共建造点(南北两个门口)
    constexpr double TIER_L2_SHARED = 200.0;    // L2平台建造点
    constexpr double TIER_MUSTIKA   = 100.0;    // 圣物(取/放) 最低层: 先建塔 不做圣物执念

    // 到点位的曼哈顿距离(米) 与策略其余部分同口径
    double DistTo(const WorldModel* wm, Area a)
    {
        const auto& p = wm->area_pose.at(a);
        return std::fabs(wm->pose_x - p.first) + std::fabs(wm->pose_y - p.second);
    }

    // 点位所属贪心层
    double TierBase(Area a)
    {
        switch(a)
        {
            case Area::L1_North_ExclusiveBuildingArea:
            case Area::L1_South_ExclusiveBuildingArea:
                return TIER_EXCLUSIVE;

            case Area::L1_North_SharedBuildingArea:
            case Area::L1_South_SharedBuildingArea:
                return TIER_L1_SHARED;

            case Area::L2_Northeast_SharedBuildingArea:
            case Area::L2_Northwest_SharedBuildingArea:
            case Area::L2_Southeast_SharedBuildingArea:
            case Area::L2_Southwest_SharedBuildingArea:
                return TIER_L2_SHARED;

            default:
                return 0.0;     // MustikaArea等 单独按 TIER_MUSTIKA 计
        }
    }

    // 侧别偏置(2026-12-07 实测需求): 共享建造点(6,1)/(6,11)落在东西镜像轴上
    // 两侧世界完全镜像+策略相同 → 必然同门对冲(同格双败死锁 脱困后又选同一个门)
    // → 西半场偏好北侧点 东半场偏好南侧点 两队各取一门 死锁自解
    // 幅度远大于路费差(~24) 又小于层差(300) → 只改平局 不改优先级
    // ⚠ 侧别必须只由静态区域表判定: 曾用 pose_x 与表的中点比较,
    //   机器人走到中点那一格时判定翻转 → 目标在 (6,1)/(6,11) 间逐回合跳动 原地震荡(实测踩坑)
    constexpr double SIDE_BIAS = 100.0;

    double SideBias(const WorldModel* wm, Area a)
    {
        const auto& pose = wm->area_pose;
        // 专属建造点在场地哪一侧 就是我在哪一侧(红专属恒西 蓝专属恒东 与自身位姿无关)
        const bool west = pose.at(Area::L1_North_ExclusiveBuildingArea).first
                        < pose.at(Area::L1_North_SharedBuildingArea).first;

        double min_y = 1e9, max_y = -1e9;
        for (const auto& [ar, p] : pose)
        {
            min_y = std::min(min_y, p.second);
            max_y = std::max(max_y, p.second);
        }
        const double mid_y = (min_y + max_y) / 2.0;
        const double half_y = (max_y - mid_y);
        if (half_y <= 0.0) return 0.0;

        const double y = pose.at(a).second;
        const double norm = (y - mid_y) / half_y;      // 北=-1 南=+1
        return (west ? -norm : norm) * SIDE_BIAS;
    }

    // 取货任务也要带层: 取这块料是为哪一层服务的 就继承那一层的基分
    // 不这么做会出现"专属区只差天块封顶 却先去取共享区的地块"——取货分只看层内价值 没有层差
    double BestTierForEarth(const WorldModel* wm, bool has_sky)
    {
        double best = 0.0;
        for (const auto& [area, info] : wm->spot_info)
        {
            if (area == Area::MustikaArea) continue;
            // 与 FetchEarthValue 同一可放口径: [地,地]可放None/OneEarth [地,天]只放OneEarth
            const bool edible = has_sky ? (info.build_state == BuildState::OneEarth)
                                        : (info.build_state == BuildState::None ||
                                           info.build_state == BuildState::OneEarth);
            if (edible) best = std::max(best, TierBase(area));
        }
        return best;
    }

    double BestTierForSky(const WorldModel* wm)
    {
        double best = 0.0;
        for (const auto& [area, info] : wm->spot_info)
            if (info.build_state == BuildState::TwoEarth) best = std::max(best, TierBase(area));
        return best;
    }
}






//判断身上是否有某物
uint8_t MissionStrategy::HowManyObj(ItemType item)
{
    uint8_t obj_num = 0;

    for(ItemType &obj : this->world_model->carrying_on)
    {
        if(obj == item) obj_num++;
    }
    
    return obj_num; 

}


void MissionStrategy::MyTowers(int& exclusive, int& shared) const
{
    exclusive = shared = 0;
    for(const auto& [area, info] : this->world_model->spot_info)
    {
        if (info.build_state != BuildState::FriendSky) continue;
        const bool is_excl = (area == Area::L1_North_ExclusiveBuildingArea || area == Area::L1_South_ExclusiveBuildingArea);
        is_excl ? exclusive++ : shared++;
    }
}






//立刻得分函数
double MissionStrategy::ImmediateScore(Area area)
{

    std::vector<Area> spotL1 = 
    {
        Area::L1_North_ExclusiveBuildingArea,
        Area::L1_South_ExclusiveBuildingArea,
        Area::L1_North_SharedBuildingArea,
        Area::L1_South_SharedBuildingArea,
        
    };

    std::vector<Area> spotL2 = 
    {
        Area::L2_Northeast_SharedBuildingArea,
        Area::L2_Northwest_SharedBuildingArea,
        Area::L2_Southeast_SharedBuildingArea,
        Area::L2_Southwest_SharedBuildingArea,
        Area::MustikaArea,

    };


    
    for(auto& k : spotL1)
    {
        if(k != area) continue;

        switch(this->world_model->spot_info.at(k).build_state)
        {
            case BuildState::None       : return MissionStrategy::L1_ONE_EARTH;
            case BuildState::OneEarth   : return MissionStrategy::L1_TWO_EARTH;      
        }

    }

    for(auto& k : spotL2)
    {
        if(k != area) continue;

        if(k == Area::MustikaArea)
        {
            return MissionStrategy::L2_MUSTIKA;
        }
        switch(this->world_model->spot_info.at(k).build_state)
        {
            case BuildState::None       : return MissionStrategy::L2_ONE_EARTH;
            case BuildState::OneEarth   : return MissionStrategy::L2_TWO_EARTH;      

        }


    }

    return 0.0;

}


//可能的未来得分
double MissionStrategy::FutureScore(Area area)
{
    const bool is_L2 = (area == Area::L2_Northeast_SharedBuildingArea ||
                        area == Area::L2_Northwest_SharedBuildingArea ||
                        area == Area::L2_Southeast_SharedBuildingArea ||
                        area == Area::L2_Southwest_SharedBuildingArea   );

    if(this->world_model->spot_info.at(area).build_state == BuildState::TwoEarth)
    {
        return (is_L2 ? MissionStrategy::L2_SKY : MissionStrategy::L1_SKY) * (COMDEF::BelongOf(area) == Belonging::Exclusive ? 1.0 : MissionStrategy::SKY_SHARED_RISK);
    }


    if(this->world_model->spot_info.at(area).build_state == BuildState::EnemySky)
    {
        return 2 * (is_L2 ? MissionStrategy::L2_SKY : MissionStrategy::L1_SKY) * (COMDEF::BelongOf(area) == Belonging::Exclusive ? 1.0 : MissionStrategy::SKY_SHARED_RISK);
    }





    return 0.0;

}


//拿取方块时的预期得分
// 取地块的未来分 = 最大的放置地块的得分 * 信任系数
double MissionStrategy::FetchEarthValue()
{
    //已经满载则退出 
    if (this->world_model->carrying_on.size() >= WorldModel::MAX_CARRYON) return 0.0;
    //可拿取的方块数
    int free_slots = WorldModel::MAX_CARRYON - (int)this->world_model->carrying_on.size();
    if (free_slots <= 0) return 0.0;
    bool has_sky = this->HowManyObj(ItemType::Sky) != 0;

    double v1 = 0.0, v2 = 0.0;                 // 最大的两个放置得分
    for (const auto& [area, info] : this->world_model->spot_info)
    {
        if (area == Area::MustikaArea) continue;
        // [地,地] 可放在None/OneEarth上 [地,天] 可放在OneEarth上并且封顶
        bool edible = has_sky ? (info.build_state == BuildState::OneEarth)
                                : (info.build_state == BuildState::None || info.build_state == BuildState::OneEarth);
        if (!edible) continue;
        double bite = this->ImmediateScore(area) + this->ConditionalScore(area);
        if (bite > v1)      { v2 = v1; v1 = bite; }
        else if (bite > v2) { v2 = bite; }
    }
    return MissionStrategy::FUTURE_TRUST * (free_slots >= 2 ? v1 + v2 : v1);
}

// 取天块的未来分 = 最好的封顶期望分 * 信任系数
double MissionStrategy::FetchSkyValue()
{
    if (this->HowManyObj(ItemType::Sky) != 0) return 0.0;               // 天块任意时刻最多1
    if (this->world_model->carrying_on.size() >= WorldModel::MAX_CARRYON) return 0.0;
    double best = 0.0;
    for (const auto& [area, info] : this->world_model->spot_info)
    {
        if (info.build_state != BuildState::TwoEarth) continue;         // 只封TWO_EARTH的顶
        best = std::max(best, this->FutureScore(area) + this->ConditionalScore(area));
    }
    return MissionStrategy::FUTURE_TRUST * best;
}







//用以判断是否需要优先完成获取圣物的条件的得分
double MissionStrategy::ConditionalScore(Area area)
{
    //以下if判断均为圣物已经被获取或放置的情况

    //已经达成获取圣物条件时return
    if(this->world_model->F_mustika_condition) return 0.0;

    //交接区已经送来了圣物
    if(this->world_model->Can_getmustika) return 0.0;

    //身上已有圣物时return
    if(this->HowManyObj(ItemType::Mustika) != 0) return 0.0;

    //圣物已经建成时return
    if(this->world_model->spot_info.at(Area::MustikaArea).build_state == BuildState::Done) return 0.0;


    int excl = 0;
    int shared = 0;
    this->MyTowers(excl, shared);
    
    if(excl < 1)
    {
        if(area == Area::L1_North_ExclusiveBuildingArea || area == Area::L1_South_ExclusiveBuildingArea)
        {
            return MissionStrategy::UNLOCK_BONUS;
        }
    }
    if(shared < 1)
    {
        if( area == Area::L1_North_SharedBuildingArea       ||
            area == Area::L1_South_SharedBuildingArea       ||
            area == Area::L2_Northeast_SharedBuildingArea   ||
            area == Area::L2_Northwest_SharedBuildingArea   ||
            area == Area::L2_Southeast_SharedBuildingArea   ||
            area == Area::L2_Southwest_SharedBuildingArea    )
        {
            return MissionStrategy::UNLOCK_BONUS;
        }
    }

    return 0.0;


}











//以下为各个任务的打分





MissionDetails MissionStrategy::ComputeScores_ChooseMission()
{

/*
任务清单:
    回交接区拿地块
    回交接区拿天块
    建造地块
    建造天块
    翻转天块
    搬运圣物


*/
    std::vector<Option> pool;   //任务池

    this->ProposeEnterField(pool);
    this->ProposeFetch(pool);
    this->ProposeBuildEarth(pool);
    this->ProposeBuildSky(pool);
    this->ProposeFlipSky(pool);
    this->ProposeMustika(pool);

    Option best;
    best.score = std::numeric_limits<double>::lowest();

    for(auto& opt : pool)
    {
        std::cout<<"[决策] 候选行: "<<COMDEF::GetID(opt.id)
                 <<" 目标区 "<<COMDEF::GetAreaName(opt.target_area)   //还没有Area名字表 先打编号
                 <<" 得分 "  <<opt.score<<"\n";


        if(opt.score > best.score)
        {
            best = opt;
        }
    }

    MissionDetails details;
    details.mission_id = MissionID::Idle;
    details.target_area = Area::None;
    details.target_x = this->world_model->pose_x;
    details.target_y = this->world_model->pose_y;


    //如果没有候选任务
    if(best.score == std::numeric_limits<double>::lowest())
    {
        return details;
    }


    details.mission_id = best.id;
    details.target_area = best.target_area;
    std::cout<<"[决策] 此时选择的任务 "<< COMDEF::GetID(details.mission_id)<<"\n";

    details.target_x = this->world_model->area_pose.at(best.target_area).first;
    details.target_y = this->world_model->area_pose.at(best.target_area).second;

    return details;


}








//大类任务的分配函数
void MissionStrategy::ProposeEnterField(std::vector<Option>& pool)
{
    if(this->world_model->field_entered == false)
    {
        Option o;
        o.id = MissionID::EnterField;
        o.target_area = Area::TransferArea;
        o.score = std::numeric_limits<double>::infinity();
        pool.push_back(o);
    }
}






void MissionStrategy::ProposeFetch(std::vector<Option>& pool)
{

    //工厂暂时没有Fetch类任务 整体停推 避免选中后无法分配
    // return;

    
    //暂定一个一个物块的取
    //当前已经达到最大携带数 就return
    uint8_t earth_num = this->HowManyObj(ItemType::Earth);
    uint8_t sky_num = this->HowManyObj(ItemType::Sky);
    const bool has_sky = (sky_num != 0);

    if(earth_num + sky_num >= WorldModel::MAX_CARRYON) return;
    if(sky_num >= 1) return;
    //判断是否还能拿东西 如果能拿就一并拿了
    double AddScore = 0;

    //查看己方专属建造点位是否可以搭建天块 若有 则提高拿天块的得分
    std::vector<Area> spot = 
    {
        Area::L1_North_ExclusiveBuildingArea,
        Area::L1_South_ExclusiveBuildingArea,
        Area::L1_North_SharedBuildingArea,
        Area::L1_South_SharedBuildingArea,
        Area::L2_Northeast_SharedBuildingArea,
        Area::L2_Northwest_SharedBuildingArea,
        Area::L2_Southeast_SharedBuildingArea,
        Area::L2_Southwest_SharedBuildingArea,
    };
    bool can_sky = false;
    bool can_earth = false;
    for(auto& k : spot)
    {
        BuildState state = this->world_model->spot_info.at(k).build_state;
        if(state == BuildState::TwoEarth) can_sky = true;
        if(state == BuildState::None || state == BuildState::OneEarth ) can_earth = true;
    }

    Option o;
    
    //打分拿天块
    if(can_sky)
    {
        o.id = MissionID::FetchSky;
        o.target_area = Area::TransferArea;
        // 层基分 = 这趟取货服务的最高层(专属1000 > L1公共500 > L2 200)
        o.score = BestTierForSky(this->world_model) + this->FetchSkyValue()
                - MissionStrategy::LAMBDA * DistTo(this->world_model, Area::TransferArea);

        pool.push_back(o);

    }

    //打分拿地块
    if(can_earth)
    {
        o.id = MissionID::FetchEarth;
        o.target_area = Area::TransferArea;
        // 层基分 = 这趟取货能服务的最好层 保证"整层建完再下一层"
        o.score = BestTierForEarth(this->world_model, has_sky) + this->FetchEarthValue()
                - MissionStrategy::LAMBDA * DistTo(this->world_model, Area::TransferArea);

        pool.push_back(o);

    }


    //打分拿圣物
    //未达成放置圣物条件    不由任务决策看 只看有没有自己有没有圣物
    // if(!this->world_model->F_mustika_condition) return;

    //交接区还没等到圣物
    if(!this->world_model->Can_getmustika) return;
    //身上已有圣物
    
    if(this->HowManyObj(ItemType::Mustika) != 0)return;
    //圣物已经放置完毕
    if(this->world_model->spot_info.at(Area::MustikaArea).build_state == BuildState::Done) return;

    // 取圣物同属最低层: 之前固定2000 会压过一切建造 与"先建塔"的贪心冲突
    o.id = MissionID::FetchMustika;
    o.target_area = Area::TransferArea;
    o.score = TIER_MUSTIKA + this->ImmediateScore(Area::MustikaArea)
            - MissionStrategy::LAMBDA * DistTo(this->world_model, Area::TransferArea);

    pool.push_back(o);

}
















void MissionStrategy::ProposeBuildEarth(std::vector<Option>& pool)
{


    //如果身上没有地块  return
    if(this->HowManyObj(ItemType::Earth) == 0)return;






    std::vector<Area> spot = 
    {
        Area::L1_North_ExclusiveBuildingArea,
        Area::L1_South_ExclusiveBuildingArea,
        Area::L1_North_SharedBuildingArea,
        Area::L1_South_SharedBuildingArea,
        Area::L2_Northeast_SharedBuildingArea,
        Area::L2_Northwest_SharedBuildingArea,
        Area::L2_Southeast_SharedBuildingArea,
        Area::L2_Southwest_SharedBuildingArea,
    };

    for(auto& k : spot)
    {
        BuildState state = this->world_model->spot_info.at(k).build_state;

        //如果塔不需要地块  continue
        if(state != BuildState::None && state != BuildState::OneEarth )  continue;


        Option o;
        o.id = MissionID::BuildEarth;
        o.target_area = k;
        // 贪心分层: 层基分决定先建哪一类点 层内按真实分值 距离做同分就近(LAMBDA=2/m)
        o.score = TierBase(k) + this->ImmediateScore(k)
                + SideBias(this->world_model, k)
                - MissionStrategy::LAMBDA * DistTo(this->world_model, k);

        pool.push_back(o);


    }



}





void MissionStrategy::ProposeBuildSky(std::vector<Option>& pool)
{

    //如果身上没有天块  return
    if(this->HowManyObj(ItemType::Sky) == 0) return;



    //查看哪些建造点可以搭建天块
    std::vector<Area> spot = 
    {
        Area::L1_North_ExclusiveBuildingArea,
        Area::L1_South_ExclusiveBuildingArea,
        Area::L1_North_SharedBuildingArea,
        Area::L1_South_SharedBuildingArea,
        Area::L2_Northeast_SharedBuildingArea,
        Area::L2_Northwest_SharedBuildingArea,
        Area::L2_Southeast_SharedBuildingArea,
        Area::L2_Southwest_SharedBuildingArea,
    };


    for(auto& k : spot)
    {
        BuildState state = this->world_model->spot_info.at(k).build_state;

        //如果不可搭建天块
        if(state != BuildState::TwoEarth)continue;

        Option o;
        o.id = MissionID::BuildSky;
        o.target_area = k;
        // 贪心分层 + 层内封顶期望分(专属点无风险折扣 共享点打折) - 路费
        o.score = TierBase(k) + this->FutureScore(k)
                + SideBias(this->world_model, k)
                - MissionStrategy::LAMBDA * DistTo(this->world_model, k);

        pool.push_back(o);

    }


}




void MissionStrategy::ProposeFlipSky(std::vector<Option>& pool)
{

    //如果有天块 无法翻转  continue
    if(this->HowManyObj(ItemType::Sky) != 0) return;


    std::vector<Area> spot = 
        {
            Area::L1_North_SharedBuildingArea,
            Area::L1_South_SharedBuildingArea,
            Area::L2_Northeast_SharedBuildingArea,
            Area::L2_Northwest_SharedBuildingArea,
            Area::L2_Southeast_SharedBuildingArea,
            Area::L2_Southwest_SharedBuildingArea,
        };


    for(auto& k : spot)
    {
        BuildState state = this->world_model->spot_info.at(k).build_state;

        //只有是敌方的天块才需要翻转
        if(state != BuildState::EnemySky) continue;

        Option o;
        o.id = MissionID::FlipSky;
        o.target_area = k;
        // 翻转最低优先级: 不给层基分 只留未来分(抢回归属的价值)
        // 任何建造/取货选项都带层基分(>=200) → 天然压过翻转
        // 只有所有建造点都放不下地块(手上也取不了料)时 翻转才成为最高分
        // 不写ifelse门控 靠分差实现"能建就不翻"
        o.score = this->FutureScore(k)
                + SideBias(this->world_model, k)
                - MissionStrategy::LAMBDA * DistTo(this->world_model, k);
        pool.push_back(o);

    }


}


void MissionStrategy::ProposeMustika(std::vector<Option>& pool)
{
    //判断有没有达成放置圣物的条件
    if(!this->world_model->F_mustika_condition) return;

    //判断身上是否有圣物
    if(this->HowManyObj(ItemType::Mustika) == 0) return; 


    Option o;
    o.id = MissionID::Mustika;
    o.target_area = Area::MustikaArea;
    // 圣物最低层: 手上带着不占地块槽 先让建造层干活 回头再放
    o.score = TIER_MUSTIKA + this->ImmediateScore(Area::MustikaArea)
            - MissionStrategy::LAMBDA * DistTo(this->world_model, Area::MustikaArea);
    
    pool.push_back(o);


}










