import csv
import json
import os
import osmnx as ox

PLACE = "District 1, Ho Chi Minh City, Vietnam"
DATA_DIR = "data"
URBAN_SPEED_MPS = 8.33  # ~30 km/h urban speed
DEFAULT_EDGE_LENGTH = 50.0
REBATE_AMOUNT = -3.0
REBATE_INTERVAL = 25
PTIT_COORDS = (106.700619, 10.789379)  # (lon, lat)
PTIT_NAME = "PTIT (Học viện Công nghệ Bưu chính Viễn thông)"
AMENITY_MAP = {
    "hospital": "hospital",
    "fuel": "gas_station",
    "university": "university",
    "college": "university",
}


# Download the drivable road network and keep the largest connected component.
def load_graph(place):
    print(f"Downloading road network for: {place}...")
    G = ox.graph_from_place(place, network_type="drive")
    G = ox.truncate.largest_component(G, strongly=False)
    print(f"Loaded graph: {G.number_of_nodes()} nodes, {G.number_of_edges()} edges")
    return G


# Fetch POIs from OSM, map them to the nearest graph nodes, and always include PTIT.
def fetch_pois(G, place):
    poi_map = {}
    try:
        pois = ox.features_from_place(place, tags={"amenity": list(AMENITY_MAP.keys())})
        for _, row in pois.iterrows():
            geom = row.geometry
            centroid = geom.centroid if geom.geom_type != "Point" else geom
            nearest_osm = ox.nearest_nodes(G, X=centroid.x, Y=centroid.y)
            amenity = row.get("amenity")
            raw_name = row.get("name")
            poi_name = raw_name if isinstance(raw_name, str) else ""
            poi_type = AMENITY_MAP.get(amenity)
            if poi_type:
                poi_map[nearest_osm] = (poi_type, poi_name)
        print(f"Mapped {len(poi_map)} POIs to nearest road nodes.")
    except Exception as e:
        print(f"Could not fetch POIs from OSM ({e}); continuing with PTIT only.")

    # Always include PTIT
    ptit_osm = ox.nearest_nodes(G, X=PTIT_COORDS[0], Y=PTIT_COORDS[1])
    poi_map[ptit_osm] = ("university", PTIT_NAME)
    return poi_map


# Write graph nodes with coordinates and POI metadata to a CSV file.
def export_nodes(G, id_map, poi_map, out_path):
    with open(out_path, "w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["id", "lat", "lon", "poi_type", "poi_name"])
        for osm_id, idx in id_map.items():
            data = G.nodes[osm_id]
            ptype, pname = poi_map.get(osm_id, ("none", ""))
            writer.writerow([
                idx,
                round(data["y"], 6),
                round(data["x"], 6),
                ptype,
                pname,
            ])


# Write deduplicated graph edges with travel time and toll rebates to a CSV file.
def export_edges(G, id_map, out_path):
    # Keep shortest edge for parallel edges
    best_edges = {}
    for u_osm, v_osm, data in G.edges(data=True):
        u, v = id_map[u_osm], id_map[v_osm]
        if u == v:
            continue
        length = round(float(data.get("length", DEFAULT_EDGE_LENGTH)), 1)
        one_way = 1 if data.get("oneway", False) else 0
        if (u, v) not in best_edges or length < best_edges[(u, v)][0]:
            best_edges[(u, v)] = (length, one_way)

    with open(out_path, "w", newline="", encoding="utf-8") as f:
        writer = csv.writer(f)
        writer.writerow(["u", "v", "length", "travel_time", "one_way", "toll_rebate"])
        for i, ((u, v), (length, one_way)) in enumerate(best_edges.items()):
            travel_time = round(length / URBAN_SPEED_MPS, 1)
            rebate = REBATE_AMOUNT if (one_way == 1 and i % REBATE_INTERVAL == 0) else 0.0
            writer.writerow([u, v, length, travel_time, one_way, rebate])

    return len(best_edges)


# Export the boundary polygon of a place to a JSON file (currently unused).
def export_border(place, out_path):
    gdf = ox.geocode_to_gdf(place)
    geom = gdf.geometry.iloc[0]
    if geom.geom_type == "MultiPolygon":
        geom = max(geom.geoms, key=lambda p: p.area)
    border_coords = [[round(y, 6), round(x, 6)] for x, y in geom.exterior.coords]
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(border_coords, f)
    print(f"Exported border ({len(border_coords)} points) to {out_path}.")


# Run the full pipeline: download graph, map POIs, and export CSV files.
def main():
    ox.settings.log_console = True
    ox.settings.use_cache = True
    os.makedirs(DATA_DIR, exist_ok=True)

    G = load_graph(PLACE)
    poi_map = fetch_pois(G, PLACE)
    id_map = {osm_id: idx for idx, osm_id in enumerate(G.nodes())}

    nodes_path = os.path.join(DATA_DIR, "nodes.csv")
    edges_path = os.path.join(DATA_DIR, "edges.csv")
    export_nodes(G, id_map, poi_map, nodes_path)
    edge_count = export_edges(G, id_map, edges_path)
    print(f"Exported {len(id_map)} nodes and {edge_count} edges to {nodes_path} and {edges_path}.")

    # Uncomment below to also export the boundary polygon
    # export_border(PLACE, os.path.join(DATA_DIR, "border.json"))


if __name__ == "__main__":
    main()
