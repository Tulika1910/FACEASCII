int train(const char *listfile, int wanted_k);   
int save_model(const char *file);
int load_model(const char *file);
void free_model();

int model_width();
int model_height();
int model_k();

void project(unsigned char *pix, double *w_out);              
void reconstruct(double *w, double *out, int use_k);         
int recognize(unsigned char *pix, int use_k, double *dist);  

void show_mean(int bw);
void show_eigenface(int index, int bw);