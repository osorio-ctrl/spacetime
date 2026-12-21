#pragma once
#include "physics.hpp"
#include "aggregate.hpp"
#include "binaries.hpp"
#include "entry.hpp"
#include "envelope.hpp"
#include <variant>

// Unresolved sources advance a bounded, lower-rate CPU simulation. The
// foreground takes ownership of that very solver, including its history.
struct Encounter {
    std::variant<physics::Sandbox,Binaries,Aggregate,Envelope,Entry> solver;
    double heat=0;
    explicit Encounter(int model) {
        if(model==21)solver.emplace<Entry>();
        else if(model>=19)solver.emplace<Envelope>().reset(model==20);
        else if(model>=14)solver.emplace<Binaries>().reset(model);
        else if(model==13)solver.emplace<Aggregate>().reset();
        else solver.emplace<physics::Sandbox>(model);
    }
    void tick(double seconds){
        std::visit([&](auto& state){state.advance(seconds);},solver);
        if(auto* b=std::get_if<physics::Sandbox>(&solver)){
            heat=b->eventTime<0?b->disruption:std::exp(-std::max(0.,b->time-b->eventTime)*.9);
        }else if(auto* b=std::get_if<Binaries>(&solver))heat=b->absorption();
        else if(auto* b=std::get_if<Entry>(&solver))heat=b->heat;
        else if(auto* b=std::get_if<Envelope>(&solver))heat=b->ignition;
    }
    void exchange(physics::Sandbox& s,Binaries& b,Aggregate& a,Entry& e,Envelope& v){
        std::visit([&](auto& state){
            using T=std::decay_t<decltype(state)>;
            if constexpr(std::is_same_v<T,physics::Sandbox>)std::swap(state,s);
            if constexpr(std::is_same_v<T,Binaries>)std::swap(state,b);
            if constexpr(std::is_same_v<T,Aggregate>)std::swap(state,a);
            if constexpr(std::is_same_v<T,Entry>)std::swap(state,e);
            if constexpr(std::is_same_v<T,Envelope>)std::swap(state,v);
        },solver);
    }
};
