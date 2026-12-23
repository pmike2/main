/*

Hierarchical Annoted A*

/Volumes/Data/perso/dev/main/doc/haa_simple.pdf
/Volumes/Data/perso/dev/main/doc/beyondastar.pdf

*/

#ifndef PATH_FIND_HIERARCHICAL
#define PATH_FIND_HIERARCHICAL

#include <string>
#include <vector>
#include <set>
#include <algorithm>
#include <array>
#include <unordered_map>
#include <unordered_set>
#include <sstream>

#include <glm/glm.hpp>

#include "utility/typedefs.h"
#include "geometry/bbox_2d.h"
#include "geometry/polygon_2d.h"
#include "pathfind/graph.h"
#include "pathfind/a_star.h"
#include "pathfind/path_find.h"


// Entrée dans un cluster
struct EntranceHPA {
	EntranceHPA();
	EntranceHPA(uint id, uint orientation, GridMovingObjectType * type);
	~EntranceHPA();
	friend std::ostream & operator << (std::ostream & os, EntranceHPA & e);


	uint _id; // id du vertex
	uint _orientation; // sur quel bord du cluster : 0->East ; 1->North ; 2->West ; 3->South
	GridMovingObjectType * _type; // type de l'objet passant par cette entrée
	EntranceHPA * _neighbour; // entrée du cluster voisin
};


// Cluster
struct ClusterHPA : IntAABB_2D {
	ClusterHPA();
	ClusterHPA(int col_min, int col_max, int lig_min, int lig_max, pt_2d grid_origin, pt_2d grid_resolution);
	~ClusterHPA();
	void set_entrances_path(GridMovingObjectType * type, uint from, uint to, Path * path); // set path entre 2 entrées
	Path * get_entrances_path(GridMovingObjectType * type, uint from, uint to); // get path entre 2 entrées
	void clear(); // suppression des entrées et des chemins
	std::string simple_str(); // pour debug
	friend std::ostream & operator << (std::ostream & os, ClusterHPA & c);


	std::array<ClusterHPA *, 4> _neighbours; // clusters voisins : 0->East ; 1->North ; 2->West ; 3->South (comme entrance._orientation)
	std::vector<EntranceHPA *> _entrances; // les entrées
	std::unordered_map<std::string, Path *> _entrances_paths; // chemins intra cluster entre les entrées; les clefs sont créées par 
	std::unordered_map<uint, Path *> _extremities_paths; // chemins entre start (ou goal) et toutes les entrées du cluster contenant start (ou goal)
	AABB_2D * _aabb; // emprise ; permet de restreindre A* au cluster
	bool _changed; // faut-il recalculer ce cluster
};


// Hierarchical Annoted A*
// TODO : essayer A_STAR_MODE = A_STAR_SIMPLE ?
struct PathFinderHPA : public PathFinder {
	PathFinderHPA();
	PathFinderHPA(A_STAR_MODE a_star_mode, pt_2d origin, pt_2d size, uint n_ligs, uint n_cols, uint cluster_size, time_point t);
	~PathFinderHPA();
	ClusterHPA * get_cluster_containing_vertex(int col, int lig); // renvoie le cluster contenant un sommet
	ClusterHPA * get_cluster_containing_vertex(uint id_vertex);
	void detect_changed_clusters(); // détecte les clusters contenant au moins un sommet ayant changé
	void set_changed2false(); // remet tous les clusters à non changé
	void gen_clusters(); // génère les clusters
	void find_cluster_entrances(ClusterHPA * cluster); // cherche les entrées d'un cluster
	void find_entrances_neighbours(ClusterHPA * cluster); // cherche les entrées voisines des entrées d'un cluster
	void find_cluster_paths(ClusterHPA * cluster); // chercher les chemins intra-cluster d'un cluster
	void abstract_graph_add_vertices(ClusterHPA * cluster); // ajoute les entrées d'un cluster au graph abstrait
	void abstract_graph_add_intra_edges(ClusterHPA * cluster); // ajoute au graph abstrait un edge par chemin entre 2 entrées au sein d'un cluster
	void abstract_graph_add_inter_edges(ClusterHPA * cluster); // ajoute au graph abstrait un edge par chemin entre 2 entrées voisines de 2 clusters
	void compute_abstract_graph(); // calcule le graphe abstrait
	bool path_find(PathFinderInput * input) override; // cherche le chemin
	friend std::ostream & operator << (std::ostream & os, PathFinderHPA & p);


	uint _cluster_size; // taille d'un cluster en nombre de sommets
	std::vector<ClusterHPA *> _clusters;
	Graph * _abstract_graph;
};


#endif
