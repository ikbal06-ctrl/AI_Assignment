#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<stdbool.h>
#include<stdint.h>
#include<string.h>
#include<unistd.h>

#define MAX 8
#define n 3
#define m 3
#define CELLS (n*m)

//Seconds between two frames. Compile with -DDELAY=0 for a fast run.
#ifndef DELAY
#define DELAY 1
#endif

//Best-first search storage
#define HASH_BITS 20
#define HASH_SIZE (1u<<HASH_BITS)
#define MAX_NODES 200000
#define BUCKETS (CELLS+1)

int tile[n][m];

//The goal we are solving towards
static const int goal[n][m]={
	{1, 2, 3},
	{8, 0, 4},
	{7, 6, 5}
};

//===========================================================================//
//Board helpers
//===========================================================================//

typedef struct{
	bool dir[4];//0->right, 1->left, 2->up, 3->down
}direction_t;

typedef struct{
	int x;
	int y;
}cordinate_t;

//One explored board. parent/move let us rebuild the solution path.
typedef struct{
	int board[n][m];
	int parent;
	int move;
	int next;
}node_t;

node_t *nodes;
uint64_t *visited;

int head[BUCKETS];
int tail[BUCKETS];
int node_count;

void init(void){
	int x=rand()%n, y=rand()%m;

	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			tile[i][j]=-1;
		}
	}
	tile[x][y]=0;
}

cordinate_t search(int key){
	cordinate_t c;
	c.x=-1;
	c.y=-1;

	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			if(tile[i][j]==key){
				c.x=i;
				c.y=j;
				return c;
			}
		}
	}
	return c;
}

void filler(void){
	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			if(tile[i][j]==0){
				continue;
			}

			int temp;
			cordinate_t c;
			do{
				temp=(rand()%MAX)+1;
				c=search(temp);
			}while(c.x!=-1);

			tile[i][j]=temp;
		}
	}
}

void display(void){
	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			printf("%d", tile[i][j]);
			printf(" ");
		}
		printf("\n");
	}
}

void swap(int *a, int *b){
	int temp=*a;
	*a=*b;
	*b=temp;
}

//===========================================================================//
//The real game logic bellow
//===========================================================================//

//How many tiles are already on their goal cell (0..9).
int count(void){
	int ct=0;

	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			if(tile[i][j]==goal[i][j]){
				ct++;
			}
		}
	}
	return ct;
}

bool is_solved(void){
	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			if(tile[i][j]!=goal[i][j]){
				return false;
			}
		}
	}
	return true;
}

//A 3x3 board is reachable from the goal only when the permutation parity
//matches the blank cell parity. This replaces the old "50% of boards are
//unsolvable" gamble: (inversions + blank index) must be even.
bool is_solvable(void){
	int p[CELLS];
	int blank=0;
	int k=0;

	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			for(int g=0; g<CELLS; g++){
				if(goal[g/m][g%m]==tile[i][j]){
					p[k]=g;
					break;
				}
			}
			if(tile[i][j]==0){
				blank=k;
			}
			k++;
		}
	}

	int inv=0;
	for(int i=0; i<CELLS; i++){
		for(int j=i+1; j<CELLS; j++){
			if(p[i]>p[j]){
				inv++;
			}
		}
	}

	return ((inv+blank)%2)==0;
}

//Swapping two numbered tiles flips the parity, so one swap is enough.
void make_solvable(void){
	if(is_solvable()){
		return;
	}

	cordinate_t a, b;
	a.x=-1;
	b.x=-1;

	for(int i=0; i<n&&b.x==-1; i++){
		for(int j=0; j<m; j++){
			if(tile[i][j]==0){
				continue;
			}
			if(a.x==-1){
				a.x=i;
				a.y=j;
			}
			else{
				b.x=i;
				b.y=j;
				break;
			}
		}
	}
	swap(&tile[a.x][a.y], &tile[b.x][b.y]);
}

//Which neighbours of the blank are inside the board.
direction_t direction(cordinate_t c){
	direction_t d;
	d.dir[0]=(c.y+1<m);
	d.dir[1]=(c.y-1>=0);
	d.dir[2]=(c.x-1>=0);
	d.dir[3]=(c.x+1<n);
	return d;
}

static const int dx[4]={0, 0, -1, 1};
static const int dy[4]={1, -1, 0, 0};

void slide(int d){
	cordinate_t c=search(0);
	swap(&tile[c.x][c.y], &tile[c.x+dx[d]][c.y+dy[d]]);
}

//===========================================================================//
//Solver: greedy best-first search.
//The old solver always took the locally best move and could bounce between
//two boards forever. This keeps the same count() heuristic but remembers
//visited boards and falls back to the next best one, so it always finishes.
//===========================================================================//

uint64_t encode(void){
	uint64_t key=0;

	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			key|=(uint64_t)tile[i][j]<<(4*(i*m+j));
		}
	}
	return key;
}

uint64_t mix(uint64_t x){
	x^=x>>33;
	x*=0xff51afd7ed558ccdULL;
	x^=x>>33;
	x*=0xc4ceb9fe1a85ec53ULL;
	x^=x>>33;
	return x;
}

//Returns true when the board was already seen.
bool seen_add(uint64_t key){
	uint32_t i=(uint32_t)(mix(key)&(HASH_SIZE-1));

	while(visited[i]!=0){
		if(visited[i]==key){
			return true;
		}
		i=(i+1)&(HASH_SIZE-1);
	}
	visited[i]=key;
	return false;
}

int add_node(int board[n][m], int parent, int move){
	if(node_count>=MAX_NODES){
		return -1;
	}

	int idx=node_count++;
	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			nodes[idx].board[i][j]=board[i][j];
		}
	}
	nodes[idx].parent=parent;
	nodes[idx].move=move;
	nodes[idx].next=-1;
	return idx;
}

void enqueue(int idx, int score){
	nodes[idx].next=-1;
	if(tail[score]!=-1){
		nodes[tail[score]].next=idx;
	}
	else{
		head[score]=idx;
	}
	tail[score]=idx;
}

int take_best(void){
	for(int score=BUCKETS-1; score>=0; score--){
		if(head[score]!=-1){
			int idx=head[score];
			head[score]=nodes[idx].next;
			if(head[score]==-1){
				tail[score]=-1;
			}
			return idx;
		}
	}
	return -1;
}

int build_path(int idx, int *moves){
	int len=0;

	while(nodes[idx].parent!=-1){
		moves[len++]=nodes[idx].move;
		idx=nodes[idx].parent;
	}

	for(int i=0; i<len/2; i++){
		int temp=moves[i];
		moves[i]=moves[len-1-i];
		moves[len-1-i]=temp;
	}
	return len;
}

bool solve(int *moves, int *len){
	for(int score=0; score<BUCKETS; score++){
		head[score]=-1;
		tail[score]=-1;
	}
	node_count=0;
	memset(visited, 0, HASH_SIZE*sizeof(uint64_t));

	int root=add_node(tile, -1, -1);
	if(root<0){
		return false;
	}
	seen_add(encode());
	enqueue(root, count());

	while(true){
		int cur=take_best();
		if(cur<0){
			return false;
		}

		for(int i=0; i<n; i++){
			for(int j=0; j<m; j++){
				tile[i][j]=nodes[cur].board[i][j];
			}
		}

		if(is_solved()){
			*len=build_path(cur, moves);
			return true;
		}

		cordinate_t c=search(0);
		direction_t d=direction(c);

		for(int k=0; k<4; k++){
			if(!d.dir[k]){
				continue;
			}

			swap(&tile[c.x][c.y], &tile[c.x+dx[k]][c.y+dy[k]]);

			if(seen_add(encode())){
				swap(&tile[c.x][c.y], &tile[c.x+dx[k]][c.y+dy[k]]);
				continue;
			}

			int child=add_node(tile, cur, k);
			int score=count();

			swap(&tile[c.x][c.y], &tile[c.x+dx[k]][c.y+dy[k]]);

			if(child<0){
				return false;
			}
			enqueue(child, score);
		}
	}
}

//===========================================================================//
//Animate the solution
//===========================================================================//

void solver(void){
	int start[n][m];
	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			start[i][j]=tile[i][j];
		}
	}

	int *moves=malloc(sizeof(int)*MAX_NODES);
	int len=0;

	if(moves==NULL||!solve(moves, &len)){
		printf("No solution found.\n");
		free(moves);
		return;
	}

	for(int i=0; i<n; i++){
		for(int j=0; j<m; j++){
			tile[i][j]=start[i][j];
		}
	}

	printf("Solution found: %d moves\n\n", len);

	for(int step=0; step<=len; step++){
		printf("Step %d/%d  (score %d/%d)\n", step, len, count(), CELLS);
		display();
		printf("\n");

		if(step<len){
			slide(moves[step]);
			sleep(DELAY);
		}
	}

	printf("Puzzle solved.\n");
	free(moves);
}

//===========================================================================//
//The main function
//===========================================================================//

int main(void){
	srand(time(NULL));

	init();
	filler();
	make_solvable();

	nodes=malloc(sizeof(node_t)*MAX_NODES);
	visited=calloc(HASH_SIZE, sizeof(uint64_t));

	if(nodes==NULL||visited==NULL){
		printf("Out of memory.\n");
		free(nodes);
		free(visited);
		return 1;
	}

	solver();

	free(nodes);
	free(visited);
	return 0;
}
