// music_diag.cpp —— 只读探针：把游戏实际拿到的曲表原样打出来
// 放到 src/client/component/iidx/music_diag.cpp，premake 的 ./src/client/**.cpp 会自带上
// 不改任何数据，只在日志里打印。打了游戏就删掉或留着都行（每次启动打一次）。

#include <std_include.hpp>
#include "loader/component_loader.hpp"

#include <game/game.hpp>
#include "component/filesystem.hpp"

#include <chrono>
#include <map>
#include <thread>

namespace iidx::music_diag
{
	namespace
	{
		void dump(const char* tag)
		{
			auto* md = iidx::get_music_data();
			if (md == nullptr)
			{
				printf("[music_diag] %s: music_data == nullptr (pattern 没找到)\n", tag);
				return;
			}

			const auto count = md->music_count;
			printf("[music_diag] %s: header=0x%08X data_version=%u music_count=%u max_entries=%u\n",
				tag, md->header, md->data_version,
				static_cast<uint32_t>(count), md->max_entries);

			const size_t limit = count < 2600 ? static_cast<size_t>(count) : 2600;
			std::map<uint32_t, uint32_t> buckets;
			uint32_t zero_id = 0;
			uint32_t no_chart = 0;
			uint32_t min_id = 0xFFFFFFFF;
			uint32_t max_id = 0;
			char first_ids[768] = {};

			for (size_t i = 0; i < limit; i++)
			{
				auto& m = md->musics[i];
				const auto id = m.song_id;
				buckets[id / 1000] += 1;
				if (id == 0)
					zero_id += 1;
				if (id < min_id)
					min_id = id;
				if (id > max_id)
					max_id = id;
				bool has_chart = false;
				for (size_t j = 0; j < 10; j++)
				{
					if (m.level[j])
					{
						has_chart = true;
						break;
					}
				}
				if (!has_chart)
					no_chart += 1;

				if (i < 24)
				{
					char tmp[32];
					snprintf(tmp, sizeof(tmp), " %u", id);
					strncat_s(first_ids, tmp, _TRUNCATE);
				}
			}

			printf("[music_diag] scanned=%llu id_range=%u..%u zero_id=%u no_chart=%u\n",
				static_cast<unsigned long long>(limit), min_id, max_id, zero_id, no_chart);
			printf("[music_diag] first24 ids:%s\n", first_ids);
			for (const auto& kv : buckets)
			{
				printf("[music_diag] bucket %u000-%u999: %u\n", kv.first, kv.first, kv.second);
			}

			const char* probes[] = {
				"/data/info/music_data.bin",
				"/data/omni_musics.bin",
				"/ac_mount/info/0/music_data.bin",
				"/laochan/music_datas",
				"/laochan/assets",
			};
			for (const auto* p : probes)
			{
				printf("[music_diag] exists %s = %d\n", p, ::filesystem::exists(p) ? 1 : 0);
			}
			printf("[music_diag] %s done\n", tag);
		}
	}

	class component final : public component_interface
	{
	public:
		void post_load() override
		{
			dump("post_load");

			std::thread([] {
				std::this_thread::sleep_for(std::chrono::seconds(15));
				dump("t+15s");
			}).detach();
		}
	};
}

REGISTER_COMPONENT(iidx::music_diag::component, launcher::game::iidx)
