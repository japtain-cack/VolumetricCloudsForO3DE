/*
* Copyright (c) Galib Arrieta (aka lumbermixalot@github, aka galibzon@github).
*
* SPDX-License-Identifier: Apache-2.0 OR MIT
*
*/
#include <AzTest/AzTest.h>
#include <VolumetricClouds/RenderPassOrder.h>

#include <initializer_list>
#include <string>

namespace VolumetricClouds
{
    namespace
    {
        auto HasPasses(std::initializer_list<const char*> present)
        {
            return [present](const char* name)
            {
                for (const char* candidate : present)
                {
                    if (std::string(candidate) == name)
                    {
                        return true;
                    }
                }
                return false;
            };
        }

        TEST(RenderPassOrderTests, NamesTheCloudRasterPass)
        {
            EXPECT_STREQ(RenderPassSlotName(RenderPassSlot::Clouds), "CloudscapeRasterPass");
        }

        TEST(RenderPassOrderTests, InsertsCloudsBeforeLaterWeatherPasses)
        {
            constexpr RenderPassSlot clouds[] = { RenderPassSlot::Clouds };

            RenderPassInsertion result = ResolveRenderPassInsertion(clouds, 1, HasPasses({}));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::Transparent);

            // The old three-anchor special case missed these and inserted before
            // TransparentPass, which is after precipitation and fog.
            result = ResolveRenderPassInsertion(clouds, 1, HasPasses({ "FogMachinePass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::FogVolume);

            result = ResolveRenderPassInsertion(clouds, 1, HasPasses({ "PrecipitationPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::PrecipitationFallback);

            result = ResolveRenderPassInsertion(
                clouds, 1, HasPasses({ "GodRaysPass", "FogMachinePass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::GodRays);
        }

        TEST(RenderPassOrderTests, InsertsCloudsAfterTheNearestUpstreamPass)
        {
            constexpr RenderPassSlot clouds[] = { RenderPassSlot::Clouds };

            RenderPassInsertion result = ResolveRenderPassInsertion(
                clouds, 1, HasPasses({ "CelestialCycleNightPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::After);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::CelestialNight);

            result = ResolveRenderPassInsertion(
                clouds, 1, HasPasses({ "SurfaceWeatherLowPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::After);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::SurfaceWeather);

            // A downstream pass wins over an upstream pass.
            result = ResolveRenderPassInsertion(
                clouds, 1, HasPasses({ "CelestialCycleNightPass", "GodRaysPass" }));
            EXPECT_EQ(result.m_mode, RenderPassInsertion::Mode::Before);
            EXPECT_EQ(result.m_anchor, RenderPassSlot::GodRays);
        }
    }
} // namespace VolumetricClouds
