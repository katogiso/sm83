#include "cartridge.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
int main() {
    std::string data(65536,0);
    data[0x147]=3; data[0x149]=3;
    data[0x4000]=1; data[0x8000]=2;
    std::istringstream input(data);
    dmg::Cartridge cart(input);
    assert(cart.read(0x4000)==1);
    cart.write(0x2000,2); assert(cart.read(0x4000)==2);
    cart.write(0x2000,0); assert(cart.read(0x4000)==1);
    cart.write(0,10); cart.write(0xa000,42);
    cart.write(0x6000,1); cart.write(0x4000,1); cart.write(0xa000,43);
    cart.write(0x4000,0); assert(cart.read(0xa000)==42);
    cart.write(0,0); assert(cart.read(0xa000)==255);
    std::puts("PASS cartridge");
}
