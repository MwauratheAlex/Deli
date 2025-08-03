#pragma once

#include <cstdio>
#include "Application.h"

int main(int argc, char** argv)
{
    auto app = Deli::CreateApplication({argc, argv});
    app->Run();
    delete app;
}
