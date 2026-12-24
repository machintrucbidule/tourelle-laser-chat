// Moteur de « proie » : fait vivre le point laser comme une petite bête que le chat chasse.
//
// Tout se calcule AU SOL, en mètres, autour du centre de la surface de jeu : les vitesses et
// les distances sont donc celles que voit le chat, quelle que soit la hauteur de la tourelle.
// L'hôte convertit ensuite la position en angles pan/tilt.
//
// Ce fichier est partagé tel quel par le firmware autonome (firmware/autonome/src/proie.h)
// et par la version ESPHome (firmware/esphome/proie.h) : garder les deux copies identiques.
#pragma once
#include <cmath>
#include <cstdint>

namespace proie {

// Comportements élémentaires
enum Etat : uint8_t {
  FIGE = 0,   // immobile, à l'affût, avec de rares tressaillements
  RAMPE,      // avance lentement
  FONCE,      // sprint court
  TREMBLE,    // petits pas nerveux dans tous les sens
  CERCLE,     // tourne en rond
  FRETILLE,   // va-et-vient rapide sur place
  CACHE,      // disparaît (laser éteint) et ressort ailleurs
  GUETTE,     // pointe le nez : petits déplacements sur place, sans s'éteindre
  FEINTE,     // part d'un côté, s'arrête net, repart ailleurs
  FUIT,       // traverse la surface de jeu à toute vitesse
  N_ETATS
};

// Styles de jeu : la part de chaque comportement (poids relatifs)
enum Style : uint8_t { PROIE = 0, CALME, NERVEUX, CACHE_CACHE, N_STYLES };

static const uint8_t POIDS[N_STYLES][N_ETATS] = {
    // FIGE RAMPE FONCE TREMBLE CERCLE FRETILLE CACHE GUETTE FEINTE FUIT
    {22, 12, 18, 10, 5, 8, 8, 6, 7, 4},   // Proie : un peu de tout
    {30, 28, 6, 6, 8, 8, 6, 6, 2, 0},     // Calme : lent, pour chaton ou vieux chat
    {12, 4, 26, 16, 4, 10, 5, 3, 12, 8},  // Nerveux : sprints et feintes
    {20, 12, 10, 6, 2, 4, 26, 10, 5, 5},  // Cache-cache : disparaît souvent
};

struct Sortie {
  float x, y;    // position au sol, en mètres, par rapport au centre de la surface de jeu
  bool visible;  // laser allumé ?
};

class Moteur {
 public:
  using Alea = float (*)();                               // nombre au hasard entre 0 et 1
  using Permis = bool (*)(float x, float y, void *ctx);   // ce point est-il autorisé ?

  // style : 0..3 ; intensite : 0,1 (paresseux) à 1 (déchaîné) ; rayon : rayon de la surface de jeu (m)
  void demarrer(int style, float intensite, float rayon, Alea alea, Permis permis = nullptr, void *ctx = nullptr) {
    style_ = (style < 0 || style >= N_STYLES) ? PROIE : style;
    I_ = borne(intensite, 0.1f, 1.0f);
    R_ = borne(rayon, 0.15f, 5.0f);
    alea_ = alea;
    permis_ = permis;
    ctx_ = ctx;
    x_ = y_ = tx_ = ty_ = 0;
    v_ = 0;
    visible_ = true;
    etat_ = FIGE;
    precedent_ = FIGE;
    reste_ = 0.6f;
    vmax_ = 0.5f;
    accel_ = 8.0f;
    // Vitesse de pointe au sol, selon le style : un chat suit bien jusqu'à 2 m/s environ
    plafond_ = style_ == CALME ? 0.4f + 0.5f * I_ : pointe() + 0.2f;
  }

  int etat() const { return etat_; }

  // Avance de dt secondes
  Sortie pas(float dt) {
    if (dt <= 0) return {x_, y_, visible_};
    if (dt > 0.1f) dt = 0.1f;
    reste_ -= dt;
    if (reste_ <= 0) choisirEtat();
    animer(dt);
    avancer(dt);
    return {x_, y_, visible_};
  }

 private:
  static float borne(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
  // Vitesse des pointes (m/s) selon l'intensité : 0,7 à 10 %, 1,4 à 50 %, 3 à 100 %
  float pointe() const { return 0.6f + 0.9f * I_ + 1.5f * I_ * I_; }
  // L'intensité change aussi ce que fait la proie : à faible intensité elle guette, rampe et tourne ;
  // à forte intensité elle fonce, feinte et fuit. k va de -0,8 (10 %) à +1 (100 %), 0 à 50 %.
  float poids(int etat) const {
    const float k = (I_ - 0.5f) * 2.0f;
    const bool vif = etat == FONCE || etat == TREMBLE || etat == FRETILLE || etat == FEINTE || etat == FUIT;
    return POIDS[style_][etat] * (vif ? 1.0f + k : 1.0f - 0.75f * k);
  }
  float r() { return alea_ ? alea_() : 0.5f; }
  float entre(float a, float b) { return a + (b - a) * r(); }

  bool ok(float x, float y) {
    if (x * x + y * y > R_ * R_) return false;
    return permis_ ? permis_(x, y, ctx_) : true;
  }

  // Choisit une cible à une distance comprise entre dmin et dmax de la position actuelle.
  // Si rien de permis n'est trouvé, on revient doucement vers le centre.
  void viser(float dmin, float dmax) {
    for (int essai = 0; essai < 14; essai++) {
      float a = r() * 6.2832f, d = entre(dmin, dmax);
      float nx = x_ + cosf(a) * d, ny = y_ + sinf(a) * d;
      if (ok(nx, ny)) {
        tx_ = nx;
        ty_ = ny;
        return;
      }
    }
    tx_ = x_ * 0.5f;
    ty_ = y_ * 0.5f;
  }

  void choisirEtat() {
    int suivant;
    // Après une course, la proie se fige souvent ; après s'être cachée, elle pointe le nez.
    // (de moins en moins quand l'intensité monte : 70 % des fois à 10 %, 25 % à 100 %)
    if ((etat_ == FONCE || etat_ == FUIT || etat_ == TREMBLE || etat_ == FEINTE) && r() < 0.75f - 0.5f * I_) {
      suivant = FIGE;
    } else if (etat_ == CACHE) {
      suivant = r() < 0.4f ? GUETTE : FIGE;
    } else {
      float total = 0;
      for (int i = 0; i < N_ETATS; i++) total += poids(i);
      suivant = FIGE;
      for (int essai = 0; essai < 6; essai++) {
        float tirage = r() * total, cumul = 0;
        for (int i = 0; i < N_ETATS; i++) {
          cumul += poids(i);
          if (tirage < cumul) {
            suivant = i;
            break;
          }
        }
        // Pas deux fois de suite le même comportement, sauf l'affût
        if (suivant != etat_ || suivant == FIGE) break;
      }
    }
    precedent_ = etat_;
    etat_ = (Etat) suivant;
    visible_ = true;
    phase_ = 0;
    sousPas_ = 0;
    accel_ = 8.0f;
    const float portee = fminf(2.0f * R_, 1.2f);  // on ne sprinte pas plus loin que la surface

    switch (etat_) {
      case FIGE:
        // Pauses : 0,9 à 5 s à 10 %, 0,5 à 3 s à 50 %, 0,25 à 0,6 s à 100 %
        reste_ = fmaxf(0.25f, entre(0.5f, 3.0f) * (1.9f - 1.7f * I_));
        tx_ = x_;
        ty_ = y_;
        vmax_ = 0.3f;
        break;
      case RAMPE:
        viser(0.15f, fminf(0.45f, 1.2f * R_));
        vmax_ = 0.05f + 0.2f * I_;
        accel_ = 1.0f;
        reste_ = entre(1.5f, 4.0f);
        break;
      case FONCE:
        viser(0.35f * portee, portee);
        vmax_ = pointe();
        accel_ = 10.0f + 12.0f * I_;
        reste_ = entre(0.4f, 0.9f);
        break;
      case TREMBLE:
        vmax_ = 0.3f + 0.9f * I_;
        reste_ = entre(0.6f, 1.8f);
        chrono_ = 0;
        break;
      case CERCLE: {
        rayonC_ = fminf(entre(0.08f, 0.25f), 0.6f * R_);
        float a = r() * 6.2832f;
        // Le cercle passe par la position actuelle
        cx_ = x_ - cosf(a) * rayonC_;
        cy_ = y_ - sinf(a) * rayonC_;
        phase_ = a;
        sens_ = r() < 0.5f ? 1.0f : -1.0f;
        vmax_ = 0.15f + 0.7f * I_;
        reste_ = entre(1.5f, 4.0f);
        break;
      }
      case FRETILLE: {
        float a = r() * 6.2832f;
        axeX_ = cosf(a);
        axeY_ = sinf(a);
        ampl_ = entre(0.04f, 0.10f);
        freq_ = entre(1.2f, 2.2f) * (0.7f + 0.5f * I_);
        cx_ = x_;
        cy_ = y_;
        vmax_ = 2.0f;
        accel_ = 20.0f;
        reste_ = entre(0.8f, 2.5f);
        break;
      }
      case CACHE:
        visible_ = false;
        // Elle ressort le plus souvent ailleurs
        if (r() < 0.65f) viser(0.3f, fminf(0.9f, 1.5f * R_));
        vmax_ = 1.0f;
        reste_ = entre(2.0f, 3.0f);  // une vraie disparition, jamais un clignotement
        break;
      case GUETTE:
        sousPas_ = 2 + (int) (r() * 1.99f);  // nombre de petits déplacements
        chrono_ = entre(0.4f, 0.9f);
        visible_ = true;
        tx_ = x_;
        ty_ = y_;
        vmax_ = 0.4f;
        reste_ = 30.0f;  // se termine d'elle-même
        break;
      case FEINTE:
        viser(0.35f * portee, portee);
        depX_ = x_;
        depY_ = y_;
        // Elle s'arrêtera entre 35 et 55 % du chemin
        coupe_ = entre(0.35f, 0.55f);
        longueur_ = hypotf(tx_ - x_, ty_ - y_);
        vmax_ = pointe();
        accel_ = 12.0f + 12.0f * I_;
        reste_ = 3.0f;
        break;
      case FUIT: {
        // Vers le côté opposé de la surface de jeu
        float d = hypotf(x_, y_);
        float ux = d > 0.02f ? -x_ / d : cosf(r() * 6.2832f);
        float uy = d > 0.02f ? -y_ / d : sinf(r() * 6.2832f);
        bool trouve = false;
        for (int essai = 0; essai < 8 && !trouve; essai++) {
          float k = entre(0.6f, 0.95f) * R_, dev = entre(-0.5f, 0.5f);
          float nx = (ux * cosf(dev) - uy * sinf(dev)) * k, ny = (ux * sinf(dev) + uy * cosf(dev)) * k;
          if (ok(nx, ny)) {
            tx_ = nx;
            ty_ = ny;
            trouve = true;
          }
        }
        if (!trouve) viser(0.3f, portee);
        vmax_ = pointe() + 0.2f;
        accel_ = 12.0f + 12.0f * I_;
        reste_ = entre(0.6f, 1.2f);
        break;
      }
      default:
        break;
    }
  }

  // Fait évoluer la cible pendant le comportement en cours
  void animer(float dt) {
    switch (etat_) {
      case FIGE:
        // Rare tressaillement d'un centimètre ou deux
        if (r() < 0.8f * dt) {
          float nx = x_ + entre(-0.015f, 0.015f), ny = y_ + entre(-0.015f, 0.015f);
          if (ok(nx, ny)) {
            tx_ = nx;
            ty_ = ny;
          }
        }
        break;
      case TREMBLE:
        chrono_ -= dt;
        if (chrono_ <= 0) {
          chrono_ = entre(0.07f, 0.14f);
          viser(0.04f, 0.10f);
        }
        break;
      case CERCLE: {
        phase_ += sens_ * (vmax_ / rayonC_) * dt;
        float nx = cx_ + cosf(phase_) * rayonC_, ny = cy_ + sinf(phase_) * rayonC_;
        if (ok(nx, ny)) {
          tx_ = nx;
          ty_ = ny;
        } else {
          sens_ = -sens_;  // rebrousse chemin au bord
        }
        break;
      }
      case FRETILLE: {
        phase_ += 6.2832f * freq_ * dt;
        float d = sinf(phase_) * ampl_;
        float nx = cx_ + axeX_ * d, ny = cy_ + axeY_ * d;
        if (ok(nx, ny)) {
          tx_ = nx;
          ty_ = ny;
        }
        break;
      }
      case GUETTE:
        chrono_ -= dt;
        if (chrono_ <= 0) {
          // Elle bouge de quelques centimètres, laser allumé (le laser ne clignote jamais)
          chrono_ = entre(0.4f, 0.9f);
          if (--sousPas_ <= 0) reste_ = chrono_;
          float nx = x_ + entre(-0.05f, 0.05f), ny = y_ + entre(-0.05f, 0.05f);
          if (ok(nx, ny)) {
            tx_ = nx;
            ty_ = ny;
          }
        }
        break;
      case FEINTE:
        if (sousPas_ == 0 && hypotf(x_ - depX_, y_ - depY_) >= coupe_ * longueur_) {
          // Arrêt net, courte hésitation, puis départ de travers ou demi-tour
          sousPas_ = 1;
          tx_ = x_;
          ty_ = y_;
          chrono_ = entre(0.12f, 0.35f);
        } else if (sousPas_ == 1) {
          chrono_ -= dt;
          if (chrono_ <= 0) {
            sousPas_ = 2;
            if (r() < 0.5f) {
              tx_ = depX_ + entre(-0.08f, 0.08f);
              ty_ = depY_ + entre(-0.08f, 0.08f);
              if (!ok(tx_, ty_)) {
                tx_ = depX_;
                ty_ = depY_;
              }
            } else {
              viser(0.2f, 0.5f);
            }
            reste_ = entre(0.4f, 0.8f);
          }
        }
        break;
      default:
        break;
    }
  }

  // Déplace la proie vers sa cible : elle accélère, et freine pour s'arrêter dessus.
  void avancer(float dt) {
    float dx = tx_ - x_, dy = ty_ - y_;
    float d = hypotf(dx, dy);
    if (d < 0.0005f) {
      v_ = 0;
      return;
    }
    float voulue = fminf(fminf(vmax_, plafond_), sqrtf(2.0f * accel_ * d));
    float dv = borne(voulue - v_, -accel_ * dt * 2.0f, accel_ * dt);
    v_ += dv;
    float pas = fminf(v_ * dt, d);
    x_ += dx / d * pas;
    y_ += dy / d * pas;
  }

  int style_ = PROIE;
  float I_ = 0.5f, R_ = 0.6f;
  Alea alea_ = nullptr;
  Permis permis_ = nullptr;
  void *ctx_ = nullptr;

  float x_ = 0, y_ = 0, tx_ = 0, ty_ = 0, v_ = 0;
  float vmax_ = 0.5f, accel_ = 8.0f, plafond_ = 1.6f;
  bool visible_ = true;
  Etat etat_ = FIGE, precedent_ = FIGE;
  float reste_ = 0, chrono_ = 0, phase_ = 0;
  int sousPas_ = 0;
  float cx_ = 0, cy_ = 0, rayonC_ = 0.1f, sens_ = 1;
  float axeX_ = 1, axeY_ = 0, ampl_ = 0.1f, freq_ = 2;
  float depX_ = 0, depY_ = 0, coupe_ = 0.4f, longueur_ = 0.5f;
};

// Instance unique, pour les hôtes qui ne peuvent pas déclarer la leur (ESPHome)
inline Moteur &moteur() {
  static Moteur m;
  return m;
}

// Conversion sol <-> angles. Repère au sol : X vers la droite, Y vers l'avant, origine au pied de la tourelle.
// pan 0 = droit devant ; tilt 0 = horizontal, négatif vers le bas ; hauteur en mètres.
inline void solVersAngles(float X, float Y, float hauteur, float &pan, float &tilt) {
  float d = hypotf(X, Y);
  if (d < 0.01f) d = 0.01f;
  pan = atan2f(X, Y) * 57.29578f;
  tilt = -atan2f(hauteur, d) * 57.29578f;
}

inline void anglesVersSol(float pan, float tilt, float hauteur, float &X, float &Y) {
  // Au-dessus de -3° le point part trop loin : on borne
  float t = tilt > -3.0f ? -3.0f : tilt;
  float d = hauteur / tanf(-t / 57.29578f);
  X = d * sinf(pan / 57.29578f);
  Y = d * cosf(pan / 57.29578f);
}

// Point du bord de la zone autorisée : à la fraction u (0..1) du côté qui va du sommet k au suivant.
// Les côtés sont des droites au sol (les murs d'une pièce), pas des droites en angles.
inline void bordZone(int k, float u, int n, const float *zone, float hauteur, float &pan, float &tilt) {
  const int j = (k + 1) % n;
  float xa, ya, xb, yb;
  anglesVersSol(zone[2 * k], zone[2 * k + 1], hauteur, xa, ya);
  anglesVersSol(zone[2 * j], zone[2 * j + 1], hauteur, xb, yb);
  solVersAngles(xa + (xb - xa) * u, ya + (yb - ya) * u, hauteur, pan, tilt);
}

// Centre de la zone autorisée : milieu, au sol, du rectangle qui contient ses n sommets
inline void centreZone(int n, const float *zone, float hauteur, float &pan, float &tilt) {
  float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
  for (int i = 0; i < n; i++) {
    float x, y;
    anglesVersSol(zone[2 * i], zone[2 * i + 1], hauteur, x, y);
    x0 = fminf(x0, x);
    x1 = fmaxf(x1, x);
    y0 = fminf(y0, y);
    y1 = fmaxf(y1, y);
  }
  solVersAngles((x0 + x1) / 2, (y0 + y1) / 2, hauteur, pan, tilt);
}

// Zone autorisée. zone : n sommets (pan, tilt) visés au laser, utilisés si n >= 3 : ils sont reliés
// par des droites au sol, et le test se fait au sol. Sinon rect = {pan gauche, pan droite, tilt bas,
// tilt haut}, en angles. interdites : 4 rectangles en angles (panA, tiltA, panB, tiltB), actifs quand
// les bits i et i+4 du masque sont à 1.
inline bool autorise(float p, float t, int n, const float *zone, const float *rect, int masque,
                     const float *interdites, float marge, float hauteur) {
  if (n >= 3) {
    float x, y, xj, yj;
    anglesVersSol(p, t, hauteur, x, y);
    anglesVersSol(zone[2 * n - 2], zone[2 * n - 1], hauteur, xj, yj);
    bool dedans = false;
    for (int i = 0; i < n; i++) {
      float xi, yi;
      anglesVersSol(zone[2 * i], zone[2 * i + 1], hauteur, xi, yi);
      if (((yi > y) != (yj > y)) && (x < (xj - xi) * (y - yi) / (yj - yi) + xi)) dedans = !dedans;
      xj = xi;
      yj = yi;
    }
    if (!dedans) return false;
  } else {
    float pmin = fminf(rect[0], rect[1]), pmax = fmaxf(rect[0], rect[1]);
    float tmin = fminf(rect[2], rect[3]), tmax = fmaxf(rect[2], rect[3]);
    if (p < pmin - 0.01f || p > pmax + 0.01f || t < tmin - 0.01f || t > tmax + 0.01f) return false;
  }
  for (int i = 0; i < 4; i++) {
    if ((masque & (1 << i)) && (masque & (16 << i))) {
      float a = interdites[4 * i], b = interdites[4 * i + 2], c = interdites[4 * i + 1], d = interdites[4 * i + 3];
      if (p >= fminf(a, b) - marge && p <= fmaxf(a, b) + marge && t >= fminf(c, d) - marge && t <= fmaxf(c, d) + marge)
        return false;
    }
  }
  return true;
}

}  // namespace proie
