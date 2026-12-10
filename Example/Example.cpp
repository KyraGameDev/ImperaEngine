
#include <ImperaEngine/ImperaEngine.hpp>
#include <iostream>


// This custom map mode renderer draws every province by the color of the owning country.
// It also draws the borders and changes the colors if the province is hovered or selected
// This implementation is more or less the default MapModeRenderer who gets used if you do not set a custom map mode renderer
class CustomMapModeRenderer : public impera::MapModeRenderer<impera::Map> {

	impera::Color m_ProvinceBorderColor = {25,25,25,255};
	impera::Color m_ProvinceBorderColorHovered = {50,50,50,255};
	impera::Color m_ProvinceBorderColorSelected = {100,100,100,255};
	impera::Color m_CountryBorderColor = {150,150,150,255};
	impera::Color m_CountryBorderColorHovered = {200,200,200,255};
	impera::Color m_CountryBorderColorSelected = {225,225,225,255};

	std::vector<uint8_t> m_BorderBuffer;

	impera::Province* m_HoveredProvince = nullptr;
	impera::Province* m_SelectedProvince = nullptr;


	static bool isProvinceBorder(impera::ProvinceId provinceId, int x, int y, const impera::Map* map) {
		for (int dx = -2; dx <= 2; ++dx) {
			for (int dy = -2; dy <= 2; ++dy) {
				if (dx == 0 && dy == 0) {
					continue;
				}
				if (dx * dx + dy * dy > 4) {
					continue;
				}
				auto pid = map->getProvinceId(x + dx, y + dy);
				if (pid != -1 && pid != provinceId) {
					return true;
				}
			}
		}
		return false;
	}
	
	
	static bool isCountryBorder(const impera::Country* country, int x, int y, const impera::Map* map) {
		for (int dx = -4; dx <= 4; ++dx) {
			for (int dy = -4; dy <= 4; ++dy) {
				if (dx == 0 && dy == 0) {
					continue;
				}
				if (dx * dx + dy * dy > 16) {
					continue;
				}
				const impera::Country* c = map->getCountryByPixel(x + dx, y + dy);
				if (c != country) {
					return true;
				}
			}
		}
		return false;
	}
	
	void calculateBorders( const impera::Map* map ) {
		if(m_BorderBuffer.size() == 0) {
			m_BorderBuffer.resize(map->getHeight() * map->getWidth());
		}
		const int mapWidth = map->getWidth();
		const int mapHeight = map->getHeight();
		for(int y = 0; y < mapHeight; ++y) {
			for(int x = 0; x < mapWidth; ++x) {
				const std::size_t index = size_t(y) * mapWidth + x;
				const impera::ProvinceId provinceId = map->getProvinceIds()[index];
				const impera::Province* province = map->getProvince(provinceId);
				if(province) {
					const impera::Country* country = map->getCountry(province->owner);
					if(isCountryBorder(country, x, y, map)) {
						m_BorderBuffer[index] = 1;
					}else if(isProvinceBorder(provinceId,x, y, map)) {
						m_BorderBuffer[index] = 2;
					} else {
						m_BorderBuffer[index] = 0;
					} 
				} else {
					m_BorderBuffer[index] = 0;
				}
			}
		}
	}

	
	public:

	virtual impera::Color getPixelColor(int x, int y, const impera::Province* province, const impera::Map* map) const {
			impera::Color color = {0,0,0,255};
			// Calculate the index of the border buffer
			const std::size_t borderIndex = (std::size_t(y) * map->getWidth() + x);
			bool selected = m_SelectedProvince == province;
			bool hovered = m_HoveredProvince == province;
			// Only set a different color if there is a valid province
			if(province) {
				// If the pixel is a CountryBorder set the country border colors
				if( m_BorderBuffer[borderIndex] == 1) {
					if(selected && province->enabled) {
						color = m_CountryBorderColorSelected;
					} else if(hovered && province->enabled) {
						color = m_CountryBorderColorHovered;
					} else {
						color = m_CountryBorderColor;
					}
				// If the pixel is a ProvinceBorder set the country border colors
				} else if(m_BorderBuffer[borderIndex] == 2) {
					if(selected && province->enabled) {
						color = m_ProvinceBorderColorSelected;
					} else if(hovered && province->enabled) {
						color = m_ProvinceBorderColorHovered;
					} else {
						color = m_ProvinceBorderColor;
					}
				// If the pixel is no border, set the country colors
				} else if(m_BorderBuffer[borderIndex] == 0) {
					// Get the owning country of the province
					const impera::Country* country = map->getCountry(province->owner);
					if(country) {
						color = country->color;
					}
					if(selected && province->enabled) {
						color.r += 50;
						color.g += 50;
						color.b += 50;
					}else if(hovered && province->enabled) {
						color.r += 25;
						color.g += 25;
						color.b += 25;
					}
				}
			}
			// If there is no valid province draw a default color
			return color;
			
		}
		
		void updateBorders( const impera::Map* map ) {
			calculateBorders( map );			
		}
		
		void setHoveredProvince(impera::Province* province) {
			m_HoveredProvince = province;
		}

		void setSelectedProvince(impera::Province* province) {
			m_SelectedProvince = province;
		}
		
		impera::Province* getHoveredProvince() {
			return m_HoveredProvince;
		}
		
		impera::Province* getSelectedProvince() {
			return m_SelectedProvince;
		}

};

using ProvinceId = uint16_t;
using CountryId = uint16_t;
	
struct Color {
	uint8_t r,g,b,a;
};
	
struct Country {
	CountryId id;
	Color color;
};
	
struct Province {
	ProvinceId id;
	CountryId owner;
	bool enabled = true;
	float minX, minY;
	float maxX, maxY;
	std::unordered_set<int> chunks;
};
	

struct World : public impera::DataContainer {
	std::vector<Province> provinces;
	std::vector<Country>  countries;
};

class MainGameState : public impera::GameState {

	impera::Map m_Map;
	impera::MapRenderer<impera::Map> m_MapRenderer;
	impera::Camera m_Camera;

	float m_ZoomFactor = 1.f;

	CustomMapModeRenderer m_MapModeRenderer;

	public:
	
	virtual bool onInit() {
		
		impera::JsonFile json;
		if(!json.open("./Data/Map/ColorToProvince.json")) {
			spdlog::error("Failed to load ColorToProvince.json");
			return -3;
		}
		std::unordered_map<uint32_t, impera::ProvinceId> colorToProvinceMap;

		if (json.contains("Entries")) {
			for (const auto& entry : json["Entries"]) {
				if (entry.contains("Color") && entry.contains("Id")) {
					const auto color = entry["Color"].get<uint32_t>();
					const auto provinceId = entry["Id"].get<impera::ProvinceId>();
					colorToProvinceMap[color] = provinceId;
				}
			}
		}
						
		spdlog::info("Compile Map");
		impera::MapCompiler mapCompiler;
		if(!mapCompiler.compile("./Data/Map/Map.bmp", colorToProvinceMap, m_Map)) {
			spdlog::error("Failed to compile map");
			return -4;
		}
			

		if(!json.open("./Data/Data/Provinces.json")) {
			spdlog::error("Failed to load Provinces.json");
			return -3;
		}
				
		if (json.contains("Provinces")) {
			for (const auto& province : json["Provinces"]) {
				if (province.contains("Id") && province.contains("Owner")) {
					const auto id = province["Id"].get<impera::ProvinceId>();
					const auto owner = province["Owner"].get<impera::CountryId>();
					const bool enabled = province["Enabled"].get<bool>();
					m_Map.addProvince( {id, owner, enabled} );
				}
			}
		}
			
		if(!json.open("./Data/Data/Countries.json")) {
			spdlog::error("Failed to load Countries.json");
			return -3;
		}

		if (json.contains("Countries")) {
			for (const auto& country : json["Countries"]) {
				if (country.contains("Id") && country.contains("R") && country.contains("G") && country.contains("B")) {
					const auto id = country["Id"].get<impera::CountryId>();
					const auto r = country["R"].get<uint8_t>();
					const auto g = country["G"].get<uint8_t>();
					const auto b = country["B"].get<uint8_t>();
					impera::Country c;
					c.id = id;
					c.color = {r,g,b,255};
					m_Map.addCountry(c);
				}
			}
		}

		spdlog::info("Create Impera::MapRenderer");
		if(!m_MapRenderer.init(&m_Map)) {
			spdlog::error("Failed to intialise Impera::MapRenderer");
			return -4;
		}
		
		spdlog::info("Create Impera::Camera");


		m_MapModeRenderer.updateBorders(&m_Map );

		return true;
	}
	
	void onEvent(const SDL_Event& event) final {
		switch(event.type) {
			case SDL_EVENT_MOUSE_MOTION:
			{	
				impera::Province* tmp = m_Map.getProvince( m_Camera.screenToWorld(event.motion.x, event.motion.y) );
				impera::Province* hovered = m_MapModeRenderer.getHoveredProvince();
				if(tmp != hovered) {
					m_MapRenderer.setRegionDirty(tmp);
					m_MapRenderer.setRegionDirty(hovered);
					m_MapModeRenderer.setHoveredProvince(tmp);
				}
			}
			break;
			case SDL_EVENT_KEY_DOWN:
				if(event.key.key == SDLK_UP) {
					m_Camera.y -= 15.0f;
				} else if( event.key.key == SDLK_DOWN) {
					m_Camera.y += 15.0f;
				} else if( event.key.key == SDLK_LEFT) {
					m_Camera.x -= 15.0f;
				} else if( event.key.key == SDLK_RIGHT) {
					m_Camera.x += 15.0f;
				}
			break;
			case SDL_EVENT_MOUSE_WHEEL:
				if(event.wheel.y > 0) {
					m_ZoomFactor += 0.05;
				} else {
					m_ZoomFactor -= 0.05;
				}
				m_Camera.zoomAt( event.wheel.mouse_x, event.wheel.mouse_y, m_ZoomFactor);
			break;
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			{
				impera::Province* hovered = m_MapModeRenderer.getHoveredProvince();
				impera::Province* selected = m_MapModeRenderer.getSelectedProvince();
				if(selected != hovered) {
					m_MapRenderer.setRegionDirty(selected);
					m_MapRenderer.setRegionDirty(hovered);
					m_MapModeRenderer.setSelectedProvince(hovered);
				}
			}
			break;
		}
		
	}
	
	void onUpdate() final {
	
	}
	
	void onDraw(SDL_Renderer* renderer) final {
		m_MapRenderer.draw(renderer, m_Camera, &m_MapModeRenderer);
	}
	
};

class IntroGameState : public impera::GameState {

	public:

};

int main(int argc, char** argv) {

	impera::ImperaEngine engine;
	engine.setTitle("ImperaEngine Example"); 
	engine.setActiveGameState<MainGameState>(); 
	engine.registerDataContainer<World>();
	
	// Run the engine (not optional)	
	return engine.run(argc, argv);

}